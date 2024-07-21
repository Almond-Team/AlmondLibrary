#include "alpch.h"
#include "PipelineCompute.h"

#include "Almond/Renderer/RendererAPI.h"
#include "Almond/Platform/Vulkan/VulkanComputePipeline.h"

namespace Almond
{
    Ref<PipelineCompute> PipelineCompute::Create(Ref<Shader> computeShader)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanComputePipeline>::Create(computeShader);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }
}
