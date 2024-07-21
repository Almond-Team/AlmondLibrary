#include "alpch.h"
#include "RenderPass.h"

#include "Renderer.h"

#include "Almond/Platform/Vulkan/VulkanRenderPass.h"

#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{
    Ref<RenderPass> RenderPass::Create(const RenderPassSpecification& spec)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: AL_CORE_ASSERT(false, "RendererAPI::None is currently not supported!");
                return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanRenderPass>::Create(spec);
        }

        AL_CORE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }
}
