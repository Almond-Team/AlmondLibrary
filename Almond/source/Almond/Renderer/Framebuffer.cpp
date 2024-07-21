#include "alpch.h"
#include "Framebuffer.h"

#include "Almond/Platform/Vulkan/VulkanFramebuffer.h"

#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{
    Ref<Framebuffer> Framebuffer::Create(const FramebufferSpecification& spec)
    {
        Ref<Framebuffer> result = nullptr;

        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: result = Ref<VulkanFramebuffer>::Create(spec);
                break;
        }
        return result;
    }
}
