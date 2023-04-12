#include "alpch.h"
#include "Framebuffer.h"

#include "Platform/Vulkan/VulkanFramebuffer.h"

#include "Almond/Renderer/RendererAPI.h"


namespace Almond
{
	Ref<Framebuffer> Framebuffer::Create(const FramebufferSpecification& spec)
	{
		switch (RendererAPI::Current())
		{
			case RendererAPIType::None:		return nullptr;
			case RendererAPIType::Vulkan:	return Ref<VulkanFramebuffer>::Create(spec);
		}
		AL_CORE_ASSERT(false, "Unknown RendererAPI");
		return nullptr;
	}
}