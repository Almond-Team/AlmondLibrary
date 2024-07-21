#include "alpch.h"

#include "UniformBufferSet.h"

#include "Almond/Renderer/Renderer.h"

#include "StorageBufferSet.h"

#include "Almond/Platform/Vulkan/VulkanStorageBufferSet.h"
#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{
    Ref<StorageBufferSet> StorageBufferSet::Create(const StorageBufferSpecification& specification, uint32_t size,
                                                   uint32_t framesInFlight)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanStorageBufferSet>::Create(
                    specification, size, framesInFlight);
        }

        AL_CORE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }
}
