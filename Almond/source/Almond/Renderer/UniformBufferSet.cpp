#include "alpch.h"
#include "UniformBufferSet.h"

#include "Platform/Vulkan/VulkanUniformBufferSet.h"

#include "Almond/Renderer/RendererAPI.h"

namespace Almond {

    Ref<UniformBufferSet> UniformBufferSet::Create(uint32_t frames)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None:    return nullptr;
            case RendererAPIType::Vulkan:  return Ref<VulkanUniformBufferSet>::Create(frames);
        }

        AL_CORE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }

}