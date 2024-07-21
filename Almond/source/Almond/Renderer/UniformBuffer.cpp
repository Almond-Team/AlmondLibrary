#include "alpch.h"
#include "UniformBuffer.h"

#include "Almond/Renderer/Renderer.h"

#include "Almond/Platform/Vulkan/VulkanUniformBuffer.h"

#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{
    Ref<UniformBuffer> UniformBuffer::Create(uint32_t size)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanUniformBuffer>::Create(size);
        }

        AL_CORE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }
}
