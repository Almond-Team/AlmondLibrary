#include "alpch.h"
#include "UniformBufferSet.h"

#include "Almond/Renderer/Renderer.h"

#include "Almond/Platform/Vulkan/VulkanUniformBufferSet.h"

#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{
    Ref<UniformBufferSet> UniformBufferSet::Create(uint32_t size, uint32_t framesInFlight)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanUniformBufferSet>::Create(size, framesInFlight);
        }

        AL_CORE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }
}
