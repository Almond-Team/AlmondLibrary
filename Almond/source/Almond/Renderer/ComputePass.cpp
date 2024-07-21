#include "alpch.h"
#include "ComputePass.h"

#include "Renderer.h"

#include "Almond/Platform/Vulkan/VulkanComputePass.h"

#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{
    Ref<ComputePass> ComputePass::Create(const ComputePassSpecification& spec)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: AL_CORE_ASSERT(false, "RendererAPI::None is currently not supported!");
                return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanComputePass>::Create(spec);
        }

        AL_CORE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }
}
