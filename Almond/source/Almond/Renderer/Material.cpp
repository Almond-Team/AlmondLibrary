#include "alpch.h"
#include "Material.h"

#include "Almond/Platform/Vulkan/VulkanMaterial.h"

#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{
    Ref<Material> Material::Create(const Ref<Shader>& shader, const std::string& name)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanMaterial>::Create(shader, name);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }

    Ref<Material> Material::Copy(const Ref<Material>& other, const std::string& name)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanMaterial>::Create(other, name);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }
}
