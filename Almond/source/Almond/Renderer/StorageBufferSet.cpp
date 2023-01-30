#include "alpch.h"
#include "StorageBufferSet.h"

#include "Platform/Vulkan/VulkanStorageBufferSet.h"
#include "Almond/Renderer/RendererAPI.h"

namespace Almond {

    Ref<StorageBufferSet> StorageBufferSet::Create(uint32_t frames)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None:    return nullptr;
            case RendererAPIType::Vulkan:  return Ref<VulkanStorageBufferSet>::Create(frames);
        }

        AL_CORE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }

}
