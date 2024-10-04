#include "alpch.h"
#include "Texture.h"

#include "Almond/Renderer/RendererAPI.h"
#include "Almond/Platform/Vulkan/VulkanTexture.h"

#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{
    Ref<Texture2D> Texture2D::Create(const TextureSpecification& specification)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanTexture2D>::Create(specification);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }

    Ref<Texture2D> Texture2D::Create(const TextureSpecification& specification, const std::filesystem::path& filepath)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanTexture2D>::Create(specification, filepath);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }

    Ref<Texture2D> Texture2D::Create(const TextureSpecification& specification, Buffer imageData)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanTexture2D>::Create(specification, imageData);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }

    Ref<Texture2D> Texture2D::CreateFromSRGB(Ref<Texture2D> texture)
    {
        TextureSpecification spec;
        spec.Width = texture->GetWidth();
        spec.Height = texture->GetHeight();
        spec.Format = ImageFormat::SRGBA;
        BufferSafe buffer;
        texture->GetImage()->CopyToHostBuffer(buffer);
        auto srgbTexture = Texture2D::Create(spec, buffer);
        return srgbTexture;
    }

    Ref<TextureCube> TextureCube::Create(const TextureSpecification& specification, Buffer imageData)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanTextureCube>::Create(specification, imageData);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }
}
