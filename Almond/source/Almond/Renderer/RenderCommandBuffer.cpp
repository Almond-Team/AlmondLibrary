#include "alpch.h"
#include "RenderCommandBuffer.h"

#include "Almond/Platform/Vulkan/VulkanRenderCommandBuffer.h"

#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{
    Ref<RenderCommandBuffer> RenderCommandBuffer::Create(uint32_t count, const std::string& debugName)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanRenderCommandBuffer>::Create(count, debugName);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }

    Ref<RenderCommandBuffer> RenderCommandBuffer::CreateFromSwapChain(const std::string& debugName)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanRenderCommandBuffer>::Create(debugName, true);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }
}
