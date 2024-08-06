#pragma once

#include "RendererContext.h"
#include "RenderCommandQueue.h"
#include "RenderPass.h"
#include "ComputePass.h"
#include "RenderCommandBuffer.h"
#include "PipelineCompute.h"
#include "Mesh.h"
#include "UniformBufferSet.h"
#include "StorageBufferSet.h"

#include "Almond/Core/Application.h"
#include "Almond/Core/RenderThread.h"

#include "RendererCapabilities.h"
#include "RendererConfig.h"

#include "GPUStats.h"

#include "Almond/Scene/Scene.h"

namespace Almond
{
    class ShaderLibrary;

    class Renderer
    {
    public:
        typedef void (*RenderCommandFn)(void*);

        static Ref<RendererContext> GetContext()
        {
            return Application::Get().GetWindow().GetRenderContext();
        }

        static void Init();
        static void Shutdown();

        static RendererCapabilities& GetCapabilities();

        static Ref<ShaderLibrary> GetShaderLibrary();

        template <typename FuncT>
        static void Submit(FuncT&& func)
        {
            auto renderCmd = [](void* ptr)
            {
                auto pFunc = (FuncT*)ptr;
                (*pFunc)();

                // NOTE: Instead of destroying we could try and enforce all items to be trivally destructible
                // however some items like uniforms which contain std::strings still exist for now
                // static_assert(std::is_trivially_destructible_v<FuncT>, "FuncT must be trivially destructible");
                pFunc->~FuncT();
            };
            auto storageBuffer = GetRenderCommandQueue().Allocate(renderCmd, sizeof(func));
            new(storageBuffer) FuncT(std::forward<FuncT>(func));
        }

        template <typename FuncT>
        static void SubmitResourceFree(FuncT&& func)
        {
            auto renderCmd = [](void* ptr)
            {
                auto pFunc = (FuncT*)ptr;
                (*pFunc)();

                // NOTE: Instead of destroying we could try and enforce all items to be trivally destructible
                // however some items like uniforms which contain std::strings still exist for now
                // static_assert(std::is_trivially_destructible_v<FuncT>, "FuncT must be trivially destructible");
                pFunc->~FuncT();
            };

            if (RenderThread::IsCurrentThreadRT())
            {
                const uint32_t index = Renderer::RT_GetCurrentFrameIndex();
                auto storageBuffer = GetRenderResourceReleaseQueue(index).Allocate(renderCmd, sizeof(func));
                new(storageBuffer) FuncT(std::forward<FuncT>((FuncT&&)func));
            }
            else
            {
                const uint32_t index = Renderer::GetCurrentFrameIndex();
                Submit([renderCmd, func, index]()
                {
                    auto storageBuffer = GetRenderResourceReleaseQueue(index).Allocate(renderCmd, sizeof(func));
                    new(storageBuffer) FuncT(std::forward<FuncT>((FuncT&&)func));
                });
            }
        }

        /*static void* Submit(RenderCommandFn fn, unsigned int size)
        {
            return s_Instance->m_CommandQueue.Allocate(fn, size);
        }*/

        static void WaitAndRender(RenderThread* renderThread);
        static void SwapQueues();

        static void RenderThreadFunc(RenderThread* renderThread);
        static uint32_t GetRenderQueueIndex();
        static uint32_t GetRenderQueueSubmissionIndex();

        // ~Actual~ Renderer here... TODO: remove confusion later

        // Render Pass API
        static void BeginRenderPass(const Ref<RenderCommandBuffer>& renderCommandBuffer, Ref<RenderPass> renderPass,
                                    bool explicitClear = false);
        static void EndRenderPass(const Ref<RenderCommandBuffer>& renderCommandBuffer);

        // Compute Pass API
        static void BeginComputePass(const Ref<RenderCommandBuffer>& renderCommandBuffer, Ref<ComputePass> computePass);
        static void EndComputePass(const Ref<RenderCommandBuffer>& renderCommandBuffer, Ref<ComputePass> computePass);
        static void DispatchCompute(const Ref<RenderCommandBuffer>& renderCommandBuffer, Ref<ComputePass> computePass,
                                    const Ref<Material>& material, const glm::uvec3& workGroups,
                                    Buffer constants = Buffer());

        static void BeginGPUPerfMarker(const Ref<RenderCommandBuffer>& renderCommandBuffer, const std::string& label,
                                       const glm::vec4& markerColor = {});
        static void InsertGPUPerfMarker(const Ref<RenderCommandBuffer>& renderCommandBuffer, const std::string& label,
                                        const glm::vec4& markerColor = {});
        static void EndGPUPerfMarker(const Ref<RenderCommandBuffer>& renderCommandBuffer);

        static void RT_BeginGPUPerfMarker(const Ref<RenderCommandBuffer>& renderCommandBuffer, const std::string& label,
                                          const glm::vec4& markerColor = {});
        static void RT_InsertGPUPerfMarker(const Ref<RenderCommandBuffer>& renderCommandBuffer,
                                           const std::string& label,
                                           const glm::vec4& markerColor = {});
        static void RT_EndGPUPerfMarker(const Ref<RenderCommandBuffer>& renderCommandBuffer);

        static void BeginFrame();
        static void EndFrame();

        static void SetSceneEnvironment(const Ref<SceneRenderer>& sceneRenderer, const Ref<Environment>& environment,
                                        const Ref<Image2D>& shadow, const Ref<Image2D>& spotShadow);
        static std::pair<Ref<TextureCube>, Ref<TextureCube>> CreateEnvironmentMap(const std::string& filepath);
        static Ref<TextureCube> CreatePreethamSky(float turbidity, float azimuth, float inclination);

        static void RenderStaticMesh(const Ref<RenderCommandBuffer>& renderCommandBuffer, const Ref<Pipeline>& pipeline,
                                     const Ref<StaticMesh>& mesh, const Ref<MeshSource>& meshSource,
                                     uint32_t submeshIndex,
                                     const Ref<MaterialTable>& materialTable, const Ref<VertexBuffer>& transformBuffer,
                                     uint32_t transformOffset, uint32_t instanceCount);
        static void RenderSubmeshInstanced(const Ref<RenderCommandBuffer>& renderCommandBuffer,
                                           const Ref<Pipeline>& pipeline,
                                           const Ref<Mesh>& mesh, const Ref<MeshSource>& meshSource,
                                           uint32_t submeshIndex,
                                           const Ref<MaterialTable>& materialTable,
                                           const Ref<VertexBuffer>& transformBuffer,
                                           uint32_t transformOffset, uint32_t boneTransformsOffset,
                                           uint32_t boneTransformStride, uint32_t instanceCount);
        static void RenderMeshWithMaterial(const Ref<RenderCommandBuffer>& renderCommandBuffer,
                                           const Ref<Pipeline>& pipeline,
                                           const Ref<Mesh>& mesh, const Ref<MeshSource>& meshSource,
                                           uint32_t submeshIndex,
                                           const Ref<VertexBuffer>& transformBuffer, uint32_t transformOffset,
                                           uint32_t boneTransformsOffset, uint32_t boneTransformStride, uint32_t instanceCount,
                                           const Ref<Material>& material, Buffer additionalUniforms = Buffer());
        static void RenderStaticMeshWithMaterial(const Ref<RenderCommandBuffer>& renderCommandBuffer,
                                                 const Ref<Pipeline>& pipeline,
                                                 const Ref<StaticMesh>& mesh, const Ref<MeshSource>& meshSource,
                                                 uint32_t submeshIndex, const Ref<VertexBuffer>& transformBuffer,
                                                 uint32_t transformOffset, uint32_t instanceCount,
                                                 const Ref<Material>& material, Buffer additionalUniforms = Buffer());
        static void RenderQuad(const Ref<RenderCommandBuffer>& renderCommandBuffer, const Ref<Pipeline>& pipeline,
                               const Ref<Material>& material, const glm::mat4& transform);
        static void SubmitFullscreenQuad(const Ref<RenderCommandBuffer>& renderCommandBuffer,
                                         const Ref<Pipeline>& pipeline,
                                         const Ref<Material>& material);
        static void SubmitFullscreenQuadWithOverrides(const Ref<RenderCommandBuffer>& renderCommandBuffer,
                                                      const Ref<Pipeline>& pipeline, const Ref<Material>& material,
                                                      Buffer vertexShaderOverrides, Buffer fragmentShaderOverrides);
        static void LightCulling(const Ref<RenderCommandBuffer>& renderCommandBuffer, Ref<ComputePass> computePass,
                                 const Ref<Material>& material, const glm::uvec3& workGroups);
        static void RenderGeometry(const Ref<RenderCommandBuffer>& renderCommandBuffer, const Ref<Pipeline>& pipeline,
                                   const Ref<Material>& material, const Ref<VertexBuffer>& vertexBuffer,
                                   const Ref<IndexBuffer>& indexBuffer,
                                   const glm::mat4& transform, uint32_t indexCount = 0);
        static void SubmitQuad(Ref<RenderCommandBuffer> renderCommandBuffer, Ref<Material> material,
                               const glm::mat4& transform = glm::mat4(1.0f));
        static void ClearImage(const Ref<RenderCommandBuffer>& renderCommandBuffer, const Ref<Image2D>& image,
                               const ImageClearValue& clearValue,
                               ImageSubresourceRange subresourceRange = ImageSubresourceRange());
        static void CopyImage(const Ref<RenderCommandBuffer>& renderCommandBuffer, const Ref<Image2D>& sourceImage,
                              const Ref<Image2D>& destinationImage);
        static void BlitImage(const Ref<RenderCommandBuffer>& renderCommandBuffer, const Ref<Image2D>& sourceImage,
                              const Ref<Image2D>& destinationImage);

        static Ref<Texture2D> GetWhiteTexture();
        static Ref<Texture2D> GetBlackTexture();
        static Ref<Texture2D> GetHilbertLut();
        static Ref<Texture2D> GetBRDFLutTexture();
        static Ref<TextureCube> GetBlackCubeTexture();
        static Ref<Environment> GetEmptyEnvironment();

        static void RegisterShaderDependency(Ref<Shader> shader, const Ref<PipelineCompute>& computePipeline);
        static void RegisterShaderDependency(Ref<Shader> shader, const Ref<Pipeline>& pipeline);
        static void RegisterShaderDependency(Ref<Shader> shader, const Ref<Material>& material);
        static void OnShaderReloaded(size_t hash);

        static uint32_t GetCurrentFrameIndex();
        static uint32_t RT_GetCurrentFrameIndex();

        static RendererConfig& GetConfig();
        static void SetConfig(const RendererConfig& config);

        static RenderCommandQueue& GetRenderResourceReleaseQueue(uint32_t index);

        // Add known macro from shader.
        static const std::unordered_map<std::string, std::string>& GetGlobalShaderMacros();
        static void AcknowledgeParsedGlobalMacros(const std::unordered_set<std::string>& macros, Ref<Shader> shader);
        static void SetMacroInShader(Ref<Shader> shader, const std::string& name, const std::string& value = "");
        static void SetGlobalMacroInShaders(const std::string& name, const std::string& value = "");
        // Returns true if any shader is actually updated.
        static bool UpdateDirtyShaders();

        static GPUMemoryStats GetGPUMemoryStats();

    private:
        static RenderCommandQueue& GetRenderCommandQueue();
    };

    namespace Utils
    {
        inline void DumpGPUInfo()
        {
            auto& caps = Renderer::GetCapabilities();
            AL_CORE_TRACE_TAG("Renderer", "GPU Info:");
            AL_CORE_TRACE_TAG("Renderer", "  Vendor: {0}", caps.Vendor);
            AL_CORE_TRACE_TAG("Renderer", "  Device: {0}", caps.Device);
            AL_CORE_TRACE_TAG("Renderer", "  Version: {0}", caps.Version);
        }
    }
}
