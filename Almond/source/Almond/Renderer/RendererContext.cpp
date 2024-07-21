#include "alpch.h"
#include "RendererContext.h"

#include "Almond/Renderer/RendererAPI.h"

#include "Almond/Platform/Vulkan/VulkanContext.h"

namespace Almond
{
    Ref<RendererContext> RendererContext::Create()
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanContext>::Create();
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }
}
