#include "alpch.h"
#include "IndexBuffer.h"

#include "Renderer.h"

#include "Almond/Platform/Vulkan/VulkanIndexBuffer.h"

#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{
    Ref<IndexBuffer> IndexBuffer::Create(uint64_t size)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanIndexBuffer>::Create(size);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }

    Ref<IndexBuffer> IndexBuffer::Create(void* data, uint64_t size)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanIndexBuffer>::Create(data, size);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }
}
