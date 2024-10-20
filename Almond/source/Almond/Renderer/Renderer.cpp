#include "alpch.h"
#include "Renderer.h"

#include "Shader.h"

#include "Renderer2D.h"
#include "RendererAPI.h"
#include "SceneRenderer.h"
#include "ShaderPack.h"

#include "Almond/Core/Timer.h"
#include "Almond/Debug/Profiler.h"
#include "Almond/Platform/Vulkan/VulkanComputePipeline.h"
#include "Almond/Platform/Vulkan/VulkanContext.h"
#include "Almond/Platform/Vulkan/VulkanRenderer.h"
#include "Almond/Library/Library.h"

#include <filesystem>
#include <format>
#include <shared_mutex>
#include <thread>
#include <unordered_map>

namespace std
{
    template <>
    struct hash<Almond::WeakRef<Almond::Shader>>
    {
        size_t operator()(const Almond::WeakRef<Almond::Shader>& shader) const noexcept
        {
            return shader->GetHash();
        }
    };
}

namespace Almond
{
    static std::unordered_map<size_t, Ref<Pipeline>> s_PipelineCache;

    static RendererAPI* s_RendererAPI = nullptr;

    struct ShaderDependencies
    {
        std::vector<Ref<PipelineCompute>> ComputePipelines;
        std::vector<Ref<Pipeline>> Pipelines;
        std::vector<Ref<Material>> Materials;
    };

    static std::unordered_map<size_t, ShaderDependencies> s_ShaderDependencies;
    static std::shared_mutex s_ShaderDependenciesMutex;
    // ShaderDependencies can be accessed (and modified) from multiple threads, hence require synchronization

    struct GlobalShaderInfo
    {
        // Macro name, set of shaders with that macro.
        std::unordered_map<std::string, std::unordered_map<size_t, WeakRef<Shader>>> ShaderGlobalMacrosMap;
        // Shaders waiting to be reloaded.
        std::unordered_set<WeakRef<Shader>> DirtyShaders;
    };

    static GlobalShaderInfo s_GlobalShaderInfo;

    void Renderer::RegisterShaderDependency(Ref<Shader> shader, const Ref<PipelineCompute>& computePipeline)
    {
        std::scoped_lock lock(s_ShaderDependenciesMutex);
        s_ShaderDependencies[shader->GetHash()].ComputePipelines.push_back(computePipeline);
    }

    void Renderer::RegisterShaderDependency(Ref<Shader> shader, const Ref<Pipeline>& pipeline)
    {
        std::scoped_lock lock(s_ShaderDependenciesMutex);
        s_ShaderDependencies[shader->GetHash()].Pipelines.push_back(pipeline);
    }

    void Renderer::RegisterShaderDependency(Ref<Shader> shader, const Ref<Material>& material)
    {
        std::scoped_lock lock(s_ShaderDependenciesMutex);
        s_ShaderDependencies[shader->GetHash()].Materials.push_back(material);
    }

    void Renderer::OnShaderReloaded(size_t hash)
    {
        ShaderDependencies dependencies;
        {
            std::shared_lock lock(s_ShaderDependenciesMutex);
            if (const auto it = s_ShaderDependencies.find(hash); it != s_ShaderDependencies.end())
            {
                dependencies = it->second;
                // expensive to copy, but we need to release the lock (in particular to avoid potential deadlock if things like material->OnShaderReloaded() happen to ask for the lock)
            }
        }
        for (auto& pipeline : dependencies.Pipelines)
        {
            pipeline->Invalidate();
        }

        for (auto& computePipeline : dependencies.ComputePipelines)
        {
            computePipeline.As<VulkanComputePipeline>()->CreatePipeline();
        }

        for (auto& material : dependencies.Materials)
        {
            material->OnShaderReloaded();
        }
    }

    uint32_t Renderer::RT_GetCurrentFrameIndex()
    {
        // Swapchain owns the Render Thread frame index
        return Application::Get().GetWindow().GetSwapChain().GetCurrentBufferIndex();
    }

    uint32_t Renderer::GetCurrentFrameIndex()
    {
        return Application::Get().GetCurrentFrameIndex();
    }

    void RendererAPI::SetAPI(RendererAPIType api)
    {
        // TODO: make sure this is called at a valid time
        AL_CORE_VERIFY(api == RendererAPIType::Vulkan, "Vulkan is currently the only supported Renderer API");
        s_CurrentRendererAPI = api;
    }

    struct RendererData
    {
        Ref<ShaderLibrary> m_ShaderLibrary;

        Ref<Texture2D> WhiteTexture;
        Ref<Texture2D> BlackTexture;
        Ref<Texture2D> BRDFLutTexture;
        Ref<Texture2D> HilbertLut;
        Ref<TextureCube> BlackCubeTexture;
        Ref<Environment> EmptyEnvironment;

        std::unordered_map<std::string, std::string> GlobalShaderMacros;
    };

    static RendererConfig s_Config;
    static RendererData* s_Data = nullptr;
    constexpr static uint32_t s_RenderCommandQueueCount = 2;
    static RenderCommandQueue* s_CommandQueue[s_RenderCommandQueueCount];
    static std::atomic<uint32_t> s_RenderCommandQueueSubmissionIndex = 0;
    static RenderCommandQueue s_ResourceFreeQueue[3];

    static RendererAPI* InitRendererAPI()
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::Vulkan: return hnew VulkanRenderer();
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }

    void Renderer::Init()
    {
        s_Data = hnew RendererData();
        s_CommandQueue[0] = hnew RenderCommandQueue();
        s_CommandQueue[1] = hnew RenderCommandQueue();

        // Make sure we don't have more frames in flight than swapchain images
        s_Config.FramesInFlight = glm::min<uint32_t>(s_Config.FramesInFlight,
                                                     Application::Get().GetWindow().GetSwapChain().GetImageCount());

        s_RendererAPI = InitRendererAPI();

        SetGlobalMacroInShaders("__AL_REFLECTION_OCCLUSION_METHOD", "0");
        SetGlobalMacroInShaders("__AL_AO_METHOD", std::format("{}", static_cast<int>(ShaderDef::GetAOMethod(true))));
        SetGlobalMacroInShaders("__AL_GTAO_COMPUTE_BENT_NORMALS", "0");

        s_Data->m_ShaderLibrary = Ref<ShaderLibrary>::Create();

        if (!s_Config.ShaderPackPath.empty())
            GetShaderLibrary()->LoadShaderPack(s_Config.ShaderPackPath);


        // NOTE: some shaders (compute) need to have optimization disabled because of a shaderc internal error
        GetShaderLibrary()->Load("Resources/Shaders/HZB.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/AlmondPBR_Static.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/AlmondPBR_Transparent.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/AlmondPBR_Anim.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/Grid.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/Wireframe.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/Wireframe_Anim.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/Skybox.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/DirShadowMap.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/DirShadowMap_Anim.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/SpotShadowMap.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/SpotShadowMap_Anim.glsl");

        //SSR
        GetShaderLibrary()->Load("Resources/Shaders/Pre-Integration.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/PostProcessing/Pre-Convolution.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/PostProcessing/SSR.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/PostProcessing/SSR-Composite.glsl");

        // Environment compute shaders
        GetShaderLibrary()->Load("Resources/Shaders/EnvironmentMipFilter.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/EquirectangularToCubeMap.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/EnvironmentIrradiance.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/PreethamSky.glsl");

        // Post-processing
        GetShaderLibrary()->Load("Resources/Shaders/PostProcessing/Bloom.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/PostProcessing/DOF.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/PostProcessing/EdgeDetection.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/PostProcessing/SceneComposite.glsl");

        // Light-culling
        GetShaderLibrary()->Load("Resources/Shaders/PreDepth.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/PreDepth_Anim.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/LightCulling.glsl");

        // Renderer2D Shaders
        GetShaderLibrary()->Load("Resources/Shaders/Renderer2D.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/Renderer2D_Line.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/Renderer2D_Circle.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/Renderer2D_Text.glsl");

        // Jump Flood Shaders
        GetShaderLibrary()->Load("Resources/Shaders/JumpFlood_Init.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/JumpFlood_Pass.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/JumpFlood_Composite.glsl");

        // GTAO
        GetShaderLibrary()->Load("Resources/Shaders/PostProcessing/GTAO.hlsl");
        GetShaderLibrary()->Load("Resources/Shaders/PostProcessing/GTAO-Denoise.glsl");

        // AO
        GetShaderLibrary()->Load("Resources/Shaders/PostProcessing/AO-Composite.glsl");

        // Misc
        GetShaderLibrary()->Load("Resources/Shaders/SelectedGeometry.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/SelectedGeometry_Anim.glsl");
        GetShaderLibrary()->Load("Resources/Shaders/TexturePass.glsl");

        // Compile shaders
        Application::Get().GetRenderThread().Pump();

        uint32_t whiteTextureData = 0xffffffff;
        TextureSpecification spec;
        spec.Format = ImageFormat::RGBA;
        spec.Width = 1;
        spec.Height = 1;
        s_Data->WhiteTexture = Texture2D::Create(spec, Buffer(&whiteTextureData, sizeof(uint32_t)));

        constexpr uint32_t blackTextureData = 0xff000000;
        s_Data->BlackTexture = Texture2D::Create(spec, Buffer(&blackTextureData, sizeof(uint32_t)));

        {
            TextureSpecification spec;
            spec.SamplerWrap = TextureWrap::Clamp;
            s_Data->BRDFLutTexture = Texture2D::Create(spec, std::filesystem::path("Resources/Renderer/BRDF_LUT.png"));
        }

        constexpr uint32_t blackCubeTextureData[6] = {
            0xff000000, 0xff000000, 0xff000000, 0xff000000, 0xff000000, 0xff000000
        };
        s_Data->BlackCubeTexture =
            TextureCube::Create(spec, Buffer(blackCubeTextureData, sizeof(blackCubeTextureData)));

        s_Data->EmptyEnvironment = Ref<Environment>::Create(s_Data->BlackCubeTexture, s_Data->BlackCubeTexture);

        // Hilbert look-up texture! It's a 64 x 64 uint16 texture
        {
            TextureSpecification spec;
            spec.Format = ImageFormat::RED16UI;
            spec.Width = 64;
            spec.Height = 64;
            spec.SamplerWrap = TextureWrap::Clamp;
            spec.SamplerFilter = TextureFilter::Nearest;

            constexpr auto HilbertIndex = [](uint32_t posX, uint32_t posY)
            {
                uint16_t index = 0u;
                for (uint16_t curLevel = 64 / 2u; curLevel > 0u; curLevel /= 2u)
                {
                    const uint16_t regionX = (posX & curLevel) > 0u;
                    const uint16_t regionY = (posY & curLevel) > 0u;
                    index += curLevel * curLevel * ((3u * regionX) ^ regionY);
                    if (regionY == 0u)
                    {
                        if (regionX == 1u)
                        {
                            posX = static_cast<uint16_t>(64 - 1u) - posX;
                            posY = static_cast<uint16_t>(64 - 1u) - posY;
                        }

                        std::swap(posX, posY);
                    }
                }
                return index;
            };

            auto data = new uint16_t[static_cast<size_t>(64 * 64)];
            for (int x = 0; x < 64; x++)
            {
                for (int y = 0; y < 64; y++)
                {
                    const uint16_t r2index = HilbertIndex(x, y);
                    AL_CORE_ASSERT(r2index < 65536);
                    data[x + 64 * y] = r2index;
                }
            }
            s_Data->HilbertLut = Texture2D::Create(spec, Buffer(data, 1));
            delete[] data;
        }

        s_RendererAPI->Init();
    }

    void Renderer::Shutdown()
    {
        {
            std::scoped_lock lock(s_ShaderDependenciesMutex);
            s_ShaderDependencies.clear();
        }
        s_RendererAPI->Shutdown();

        delete s_Data;

        // Resource release queue
        for (uint32_t i = 0; i < s_Config.FramesInFlight; i++)
        {
            auto& queue = GetRenderResourceReleaseQueue(i);
            queue.Execute();
        }

        delete s_CommandQueue[0];
        delete s_CommandQueue[1];
    }

    RendererCapabilities& Renderer::GetCapabilities()
    {
        return s_RendererAPI->GetCapabilities();
    }

    Ref<ShaderLibrary> Renderer::GetShaderLibrary()
    {
        return s_Data->m_ShaderLibrary;
    }

    void Renderer::RenderThreadFunc(RenderThread* renderThread)
    {
        AL_PROFILE_THREAD("Render Thread");

        while (renderThread->IsRunning())
        {
            WaitAndRender(renderThread);
        }
    }

    void Renderer::WaitAndRender(RenderThread* renderThread)
    {
        AL_PROFILE_FUNC();
        auto& performanceTimers = Application::Get().m_PerformanceTimers;

        // Wait for kick, then set render thread to busy
        {
            AL_PROFILE_SCOPE("Wait");
            Timer waitTimer;
            renderThread->WaitAndSet(RenderThread::State::Kick, RenderThread::State::Busy);
            performanceTimers.RenderThreadWaitTime = waitTimer.ElapsedMillis();
        }

        Timer workTimer;
        s_CommandQueue[GetRenderQueueIndex()]->Execute();

        // Rendering has completed, set state to idle
        renderThread->Set(RenderThread::State::Idle);

        performanceTimers.RenderThreadWorkTime = workTimer.ElapsedMillis();
    }

    void Renderer::SwapQueues()
    {
        s_RenderCommandQueueSubmissionIndex = (s_RenderCommandQueueSubmissionIndex + 1) % s_RenderCommandQueueCount;
    }

    uint32_t Renderer::GetRenderQueueIndex()
    {
        return (s_RenderCommandQueueSubmissionIndex + 1) % s_RenderCommandQueueCount;
    }

    uint32_t Renderer::GetRenderQueueSubmissionIndex()
    {
        return s_RenderCommandQueueSubmissionIndex;
    }

    void Renderer::BeginRenderPass(const Ref<RenderCommandBuffer>& renderCommandBuffer, Ref<RenderPass> renderPass,
                                   bool explicitClear)
    {
        AL_CORE_ASSERT(renderPass, "RenderPass cannot be null!");

        s_RendererAPI->BeginRenderPass(renderCommandBuffer, renderPass, explicitClear);
    }

    void Renderer::EndRenderPass(const Ref<RenderCommandBuffer>& renderCommandBuffer)
    {
        s_RendererAPI->EndRenderPass(renderCommandBuffer);
    }

    void Renderer::BeginComputePass(const Ref<RenderCommandBuffer>& renderCommandBuffer, Ref<ComputePass> computePass)
    {
        AL_CORE_ASSERT(computePass, "ComputePass cannot be null!");

        s_RendererAPI->BeginComputePass(renderCommandBuffer, computePass);
    }

    void Renderer::EndComputePass(const Ref<RenderCommandBuffer>& renderCommandBuffer, Ref<ComputePass> computePass)
    {
        s_RendererAPI->EndComputePass(renderCommandBuffer, computePass);
    }

    void Renderer::DispatchCompute(const Ref<RenderCommandBuffer>& renderCommandBuffer, Ref<ComputePass> computePass,
                                   const Ref<Material>& material, const glm::uvec3& workGroups, Buffer constants)
    {
        s_RendererAPI->DispatchCompute(renderCommandBuffer, computePass, material, workGroups, constants);
    }

    void Renderer::InsertGPUPerfMarker(const Ref<RenderCommandBuffer>& renderCommandBuffer, const std::string& label,
                                       const glm::vec4& color)
    {
        s_RendererAPI->InsertGPUPerfMarker(renderCommandBuffer, label, color);
    }

    void Renderer::BeginGPUPerfMarker(const Ref<RenderCommandBuffer>& renderCommandBuffer, const std::string& label,
                                      const glm::vec4& markerColor)
    {
        s_RendererAPI->BeginGPUPerfMarker(renderCommandBuffer, label, markerColor);
    }

    void Renderer::EndGPUPerfMarker(const Ref<RenderCommandBuffer>& renderCommandBuffer)
    {
        s_RendererAPI->EndGPUPerfMarker(renderCommandBuffer);
    }

    void Renderer::RT_InsertGPUPerfMarker(const Ref<RenderCommandBuffer>& renderCommandBuffer, const std::string& label,
                                          const glm::vec4& color)
    {
        s_RendererAPI->RT_InsertGPUPerfMarker(renderCommandBuffer, label, color);
    }

    void Renderer::RT_BeginGPUPerfMarker(const Ref<RenderCommandBuffer>& renderCommandBuffer, const std::string& label,
                                         const glm::vec4& markerColor)
    {
        s_RendererAPI->RT_BeginGPUPerfMarker(renderCommandBuffer, label, markerColor);
    }

    void Renderer::RT_EndGPUPerfMarker(const Ref<RenderCommandBuffer>& renderCommandBuffer)
    {
        s_RendererAPI->RT_EndGPUPerfMarker(renderCommandBuffer);
    }

    void Renderer::BeginFrame()
    {
        s_RendererAPI->BeginFrame();
    }

    void Renderer::EndFrame()
    {
        s_RendererAPI->EndFrame();
    }

    void Renderer::SetSceneEnvironment(const Ref<SceneRenderer>& sceneRenderer, const Ref<Environment>& environment,
                                       const Ref<Image2D>& shadow, const Ref<Image2D>& spotShadow)
    {
        s_RendererAPI->SetSceneEnvironment(sceneRenderer, environment, shadow, spotShadow);
    }

    std::pair<Ref<TextureCube>, Ref<TextureCube>> Renderer::CreateEnvironmentMap(const std::string& filepath)
    {
        return s_RendererAPI->CreateEnvironmentMap(filepath);
    }

    void Renderer::LightCulling(const Ref<RenderCommandBuffer>& renderCommandBuffer, Ref<ComputePass> computePass,
                                const Ref<Material>& material, const glm::uvec3& workGroups)
    {
        s_RendererAPI->LightCulling(renderCommandBuffer, computePass, material, workGroups);
    }

    Ref<TextureCube> Renderer::CreatePreethamSky(float turbidity, float azimuth, float inclination)
    {
        return s_RendererAPI->CreatePreethamSky(turbidity, azimuth, inclination);
    }

    void Renderer::RenderStaticMesh(const Ref<RenderCommandBuffer>& renderCommandBuffer, const Ref<Pipeline>& pipeline,
                                    const Ref<StaticMesh>& mesh, const Ref<MeshSource>& meshSource,
                                    uint32_t submeshIndex,
                                    const Ref<MaterialTable>& materialTable, const Ref<VertexBuffer>& transformBuffer,
                                    uint32_t transformOffset, uint32_t instanceCount)
    {
        s_RendererAPI->RenderStaticMesh(renderCommandBuffer, pipeline, mesh, meshSource, submeshIndex, materialTable,
                                        transformBuffer, transformOffset, instanceCount);
    }

#if 0
	void Renderer::RenderSubmesh(Ref<RenderCommandBuffer> renderCommandBuffer, Ref<Pipeline> pipeline, Ref<UniformBufferSet> uniformBufferSet, Ref<StorageBufferSet> storageBufferSet, Ref<Mesh> mesh, uint32_t submeshIndex, Ref<MaterialTable> materialTable, const glm::mat4& transform)
	{
		s_RendererAPI->RenderSubmesh(renderCommandBuffer, pipeline, uniformBufferSet, storageBufferSet, mesh, submeshIndex, materialTable, transform);
	}
#endif

    void Renderer::RenderSubmeshInstanced(const Ref<RenderCommandBuffer>& renderCommandBuffer,
                                          const Ref<Pipeline>& pipeline, const Ref<Mesh>& mesh,
                                          const Ref<MeshSource>& meshSource,
                                          uint32_t submeshIndex, const Ref<MaterialTable>& materialTable,
                                          const Ref<VertexBuffer>& transformBuffer, uint32_t transformOffset,
                                          uint32_t boneTransformsOffset, uint32_t boneTransformsStride,
                                          uint32_t instanceCount)
    {
        s_RendererAPI->RenderSubmeshInstanced(renderCommandBuffer, pipeline, mesh, meshSource, submeshIndex,
                                              materialTable, transformBuffer, transformOffset, boneTransformsOffset,
                                              boneTransformsStride, instanceCount);
    }

    void Renderer::RenderMeshWithMaterial(const Ref<RenderCommandBuffer>& renderCommandBuffer,
                                          const Ref<Pipeline>& pipeline,
                                          const Ref<Mesh>& mesh, const Ref<MeshSource>& meshSource,
                                          uint32_t submeshIndex,
                                          const Ref<VertexBuffer>& transformBuffer, uint32_t transformOffset,
                                          uint32_t boneTransformsOffset, uint32_t boneTransformsStride,
                                          uint32_t instanceCount, const Ref<Material>& material,
                                          Buffer additionalUniforms)
    {
        s_RendererAPI->RenderMeshWithMaterial(renderCommandBuffer, pipeline, mesh, meshSource, submeshIndex, material,
                                              transformBuffer, transformOffset, boneTransformsOffset,
                                              boneTransformsStride, instanceCount, additionalUniforms);
    }

    void Renderer::RenderStaticMeshWithMaterial(const Ref<RenderCommandBuffer>& renderCommandBuffer,
                                                const Ref<Pipeline>& pipeline,
                                                const Ref<StaticMesh>& mesh, const Ref<MeshSource>& meshSource,
                                                uint32_t submeshIndex,
                                                const Ref<VertexBuffer>& transformBuffer, uint32_t transformOffset,
                                                uint32_t instanceCount, const Ref<Material>& material,
                                                Buffer additionalUniforms)
    {
        s_RendererAPI->RenderStaticMeshWithMaterial(renderCommandBuffer, pipeline, mesh, meshSource, submeshIndex,
                                                    material, transformBuffer, transformOffset, instanceCount,
                                                    additionalUniforms);
    }

    void Renderer::RenderQuad(const Ref<RenderCommandBuffer>& renderCommandBuffer, const Ref<Pipeline>& pipeline,
                              const Ref<Material>& material, const glm::mat4& transform)
    {
        s_RendererAPI->RenderQuad(renderCommandBuffer, pipeline, material, transform);
    }

    void Renderer::RenderGeometry(const Ref<RenderCommandBuffer>& renderCommandBuffer, const Ref<Pipeline>& pipeline,
                                  const Ref<Material>& material, const Ref<VertexBuffer>& vertexBuffer,
                                  const Ref<IndexBuffer>& indexBuffer,
                                  const glm::mat4& transform, uint32_t indexCount /*= 0*/)
    {
        s_RendererAPI->RenderGeometry(renderCommandBuffer, pipeline, material, vertexBuffer, indexBuffer, transform,
                                      indexCount);
    }

    void Renderer::SubmitQuad(Ref<RenderCommandBuffer> renderCommandBuffer, Ref<Material> material,
                              const glm::mat4& transform)
    {
        AL_CORE_ASSERT(false, "Not Implemented");
        /*bool depthTest = true;
        if (material)
        {
                material->Bind();
                depthTest = material->GetFlag(MaterialFlag::DepthTest);
                cullFace = !material->GetFlag(MaterialFlag::TwoSided);

                auto shader = material->GetShader();
                shader->SetUniformBuffer("Transform", &transform, sizeof(glm::mat4));
        }

        s_Data->m_FullscreenQuadVertexBuffer->Bind();
        s_Data->m_FullscreenQuadPipeline->Bind();
        s_Data->m_FullscreenQuadIndexBuffer->Bind();
        Renderer::DrawIndexed(6, PrimitiveType::Triangles, depthTest);*/
    }

    void Renderer::ClearImage(const Ref<RenderCommandBuffer>& renderCommandBuffer, const Ref<Image2D>& image,
                              const ImageClearValue& clearValue, ImageSubresourceRange subresourceRange)
    {
        s_RendererAPI->ClearImage(renderCommandBuffer, image, clearValue, subresourceRange);
    }

    void Renderer::CopyImage(const Ref<RenderCommandBuffer>& renderCommandBuffer, const Ref<Image2D>& sourceImage,
                             const Ref<Image2D>& destinationImage)
    {
        s_RendererAPI->CopyImage(renderCommandBuffer, sourceImage, destinationImage);
    }

    void Renderer::BlitImage(const Ref<RenderCommandBuffer>& renderCommandBuffer, const Ref<Image2D>& sourceImage,
                             const Ref<Image2D>& destinationImage)
    {
        s_RendererAPI->BlitImage(renderCommandBuffer, sourceImage, destinationImage);
    }

    void Renderer::SubmitFullscreenQuad(const Ref<RenderCommandBuffer>& renderCommandBuffer,
                                        const Ref<Pipeline>& pipeline,
                                        const Ref<Material>& material)
    {
        s_RendererAPI->SubmitFullscreenQuad(renderCommandBuffer, pipeline, material);
    }

    void Renderer::SubmitFullscreenQuadWithOverrides(const Ref<RenderCommandBuffer>& renderCommandBuffer,
                                                     const Ref<Pipeline>& pipeline, const Ref<Material>& material,
                                                     Buffer vertexShaderOverrides, Buffer fragmentShaderOverrides)
    {
        s_RendererAPI->SubmitFullscreenQuadWithOverrides(renderCommandBuffer, pipeline, material, vertexShaderOverrides,
                                                         fragmentShaderOverrides);
    }

#if 0
	void Renderer::SubmitFullscreenQuad(Ref<Material> material)
	{
		// Retrieve pipeline from cache
		auto& shader = material->GetShader();
		auto hash = shader->GetHash();
		if (s_PipelineCache.find(hash) == s_PipelineCache.end())
		{
			// Create pipeline
			PipelineSpecification spec = s_Data->m_FullscreenQuadPipelineSpec;
			spec.Shader = shader;
			spec.DebugName = "Renderer-FullscreenQuad-" + shader->GetName();
			s_PipelineCache[hash] = Pipeline::Create(spec);
		}

		auto& pipeline = s_PipelineCache[hash];

		bool depthTest = true;
		bool cullFace = true;
		if (material)
		{
			// material->Bind();
			depthTest = material->GetFlag(MaterialFlag::DepthTest);
			cullFace = !material->GetFlag(MaterialFlag::TwoSided);
		}

		s_Data->FullscreenQuadVertexBuffer->Bind();
		pipeline->Bind();
		s_Data->FullscreenQuadIndexBuffer->Bind();
		Renderer::DrawIndexed(6, PrimitiveType::Triangles, depthTest);
}
#endif

    Ref<Texture2D> Renderer::GetWhiteTexture()
    {
        return s_Data->WhiteTexture;
    }

    Ref<Texture2D> Renderer::GetBlackTexture()
    {
        return s_Data->BlackTexture;
    }

    Ref<Texture2D> Renderer::GetHilbertLut()
    {
        return s_Data->HilbertLut;
    }

    Ref<Texture2D> Renderer::GetBRDFLutTexture()
    {
        return s_Data->BRDFLutTexture;
    }

    Ref<TextureCube> Renderer::GetBlackCubeTexture()
    {
        return s_Data->BlackCubeTexture;
    }


    Ref<Environment> Renderer::GetEmptyEnvironment()
    {
        return s_Data->EmptyEnvironment;
    }

    RenderCommandQueue& Renderer::GetRenderCommandQueue()
    {
        return *s_CommandQueue[s_RenderCommandQueueSubmissionIndex];
    }

    RenderCommandQueue& Renderer::GetRenderResourceReleaseQueue(uint32_t index)
    {
        return s_ResourceFreeQueue[index];
    }


    const std::unordered_map<std::string, std::string>& Renderer::GetGlobalShaderMacros()
    {
        return s_Data->GlobalShaderMacros;
    }

    RendererConfig& Renderer::GetConfig()
    {
        return s_Config;
    }

    void Renderer::SetConfig(const RendererConfig& config)
    {
        s_Config = config;
    }

    void Renderer::AcknowledgeParsedGlobalMacros(const std::unordered_set<std::string>& macros, Ref<Shader> shader)
    {
        for (const std::string& macro : macros)
        {
            s_GlobalShaderInfo.ShaderGlobalMacrosMap[macro][shader->GetHash()] = shader;
        }
    }

    void Renderer::SetMacroInShader(Ref<Shader> shader, const std::string& name, const std::string& value)
    {
        shader->SetMacro(name, value);
        s_GlobalShaderInfo.DirtyShaders.emplace(shader.Raw());
    }

    void Renderer::SetGlobalMacroInShaders(const std::string& name, const std::string& value)
    {
        if (s_Data->GlobalShaderMacros.contains(name))
        {
            if (s_Data->GlobalShaderMacros.at(name) == value)
                return;
        }

        s_Data->GlobalShaderMacros[name] = value;

        if (!s_GlobalShaderInfo.ShaderGlobalMacrosMap.contains(name))
        {
            AL_CORE_WARN_TAG("Renderer", "No shaders with {} macro found", name);
            return;
        }

        AL_CORE_ASSERT(s_GlobalShaderInfo.ShaderGlobalMacrosMap.contains(name),
                       "Macro has not been passed from any shader!");
        for (auto& [hash, shader] : s_GlobalShaderInfo.ShaderGlobalMacrosMap.at(name))
        {
            AL_CORE_ASSERT(shader.IsValid(), "Shader is deleted!");
            s_GlobalShaderInfo.DirtyShaders.emplace(shader);
        }
    }

    bool Renderer::UpdateDirtyShaders()
    {
        // TODO(Yan): how is this going to work for dist?
        const bool updatedAnyShaders = s_GlobalShaderInfo.DirtyShaders.size();
        for (WeakRef<Shader> shader : s_GlobalShaderInfo.DirtyShaders)
        {
            AL_CORE_ASSERT(shader.IsValid(), "Shader is deleted!");
            shader->RT_Reload(true);
        }
        s_GlobalShaderInfo.DirtyShaders.clear();

        return updatedAnyShaders;
    }

    GPUMemoryStats Renderer::GetGPUMemoryStats()
    {
        return VulkanAllocator::GetStats();
    }
}
