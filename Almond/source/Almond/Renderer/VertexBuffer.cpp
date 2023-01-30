#include "alpch.h"
#include "VertexBuffer.h"

#include "Renderer.h"

#include "Platform/Vulkan/VulkanVertexBuffer.h"

#include "Almond/Renderer/RendererAPI.h"

namespace Almond
{

	Ref<VertexBuffer> VertexBuffer::Create(void* data, uint32_t size, VertexBufferUsage usage)
	{
		switch (RendererAPI::Current())
		{
			case RendererAPIType::None:    return nullptr;
			case RendererAPIType::Vulkan:  return Ref<VulkanVertexBuffer>::Create(data, size, usage);
		}
		AL_CORE_ASSERT(false, "Unknown RendererAPI");
		return nullptr;
	}

	Ref<VertexBuffer> VertexBuffer::Create(uint32_t size, VertexBufferUsage usage)
	{
		switch (RendererAPI::Current())
		{
			case RendererAPIType::None:    return nullptr;
			case RendererAPIType::Vulkan:  return Ref<VulkanVertexBuffer>::Create(size, usage);
		}
		AL_CORE_ASSERT(false, "Unknown RendererAPI");
		return nullptr;
	}

}