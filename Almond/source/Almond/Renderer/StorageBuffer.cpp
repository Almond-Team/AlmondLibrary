#include "alpch.h"
#include "StorageBuffer.h"

#include "Platform/Vulkan/VulkanStorageBuffer.h"
#include "Almond/Renderer/RendererAPI.h"

namespace Almond {

    Ref<StorageBuffer> StorageBuffer::Create(uint32_t size, uint32_t binding)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None:     return nullptr;
            case RendererAPIType::Vulkan:   return Ref<VulkanStorageBuffer>::Create(size, binding);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }

}

