#include "alpch.h"
#include "UniformBuffer.h"

#include "Platform/Vulkan/VulkanUniformBuffer.h"

#include "Almond/Renderer/RendererAPI.h"

using namespace Almond;

Ref<UniformBuffer> UniformBuffer::Create(uint32_t size, uint32_t binding)
{
	switch (RendererAPI::Current())
	{
		case RendererAPIType::None:     return nullptr;
		case RendererAPIType::Vulkan:	return Ref<VulkanUniformBuffer>::Create(size, binding);
	}
	AL_CORE_ASSERT(false, "Unknown RendererAPI!");
	return nullptr;
}