#include "alpch.h"
#include "Image.h"

#include "Almond/Platform/Vulkan/VulkanImage.h"

#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{
    Ref<Image2D> Image2D::Create(const ImageSpecification& specification, Buffer buffer)
    {
        AL_CORE_VERIFY(!buffer);

        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanImage2D>::Create(specification);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }

    Ref<ImageView> ImageView::Create(const ImageViewSpecification& specification)
    {
        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan: return Ref<VulkanImageView>::Create(specification);
        }
        AL_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }
}
