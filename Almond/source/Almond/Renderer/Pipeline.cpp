#include "alpch.h"
#include "Pipeline.h"

#include "Renderer.h"

#include "Almond/Platform/Vulkan/VulkanPipeline.h"

#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{
    Ref<Pipeline> Pipeline::Create(const PipelineSpecification& spec)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanPipeline>::Create(spec);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }
}
