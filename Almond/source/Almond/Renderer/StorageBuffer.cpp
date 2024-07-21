#include "alpch.h"
#include "StorageBuffer.h"

#include "Almond/Platform/Vulkan/VulkanStorageBuffer.h"
#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{
    Ref<StorageBuffer> StorageBuffer::Create(uint32_t size, const StorageBufferSpecification& specification)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanStorageBuffer>::Create(size, specification);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }
}
