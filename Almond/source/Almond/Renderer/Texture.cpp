#include "alpch.h"
#include "Texture.h"

#include "Almond/Renderer/RendererAPI.h"
#include "Platform/Vulkan/VulkanTexture.h"

using namespace Almond;

Ref<Texture2D> Texture2D::Create(ImageFormat format, uint32_t width, uint32_t height, const void* data, const TextureProperties& properties)
{
	switch (RendererAPI::Current())
	{
		case RendererAPIType::None: return nullptr;
		case RendererAPIType::Vulkan: return Ref<VulkanTexture2D>::Create(format, width, height, data, properties);
	}
	AL_CORE_ASSERT(false, "Unknown RendererAPI");
	return nullptr;
}

Ref<Texture2D> Texture2D::Create(const std::string& path, const TextureProperties& properties)
{
	switch (RendererAPI::Current())
	{
		case RendererAPIType::None: return nullptr;
		case RendererAPIType::Vulkan: return Ref<VulkanTexture2D>::Create(path, properties);
	}
	AL_CORE_ASSERT(false, "Unknown RendererAPI");
	return nullptr;
}

Ref<TextureCube> TextureCube::Create(ImageFormat format, uint32_t width, uint32_t height, const void* data, const TextureProperties& properties)
{
	switch (RendererAPI::Current())
	{
		case RendererAPIType::None: return nullptr;
		case RendererAPIType::Vulkan: return Ref<VulkanTextureCube>::Create(format, width, height, data, properties);
	}
	AL_CORE_ASSERT(false, "Unknown RendererAPI");
	return nullptr;
}

Ref<TextureCube> TextureCube::Create(const std::string& path, const TextureProperties& properties)
{
	switch (RendererAPI::Current())
	{
		case RendererAPIType::None: return nullptr;
		case RendererAPIType::Vulkan: return Ref<VulkanTextureCube>::Create(path, properties);
	}
	AL_CORE_ASSERT(false, "Unknown RendererAPI");
	return nullptr;
}