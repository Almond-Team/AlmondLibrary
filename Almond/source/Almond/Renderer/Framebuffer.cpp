#include "alpch.h"
#include "Framebuffer.h"

#include "Almond/Renderer/Renderer.h"

#include "Platform/OpenGL/OpenGLFramebuffer.h"

using namespace Almond;

Ref<Framebuffer> Framebuffer::Create(const FramebufferSpecification& spec)
{
	switch (Renderer::GetAPI())
	{
		case RendererAPI::API::None:    AL_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
		case RendererAPI::API::OpenGL:  return CreateRef<OpenGLFramebuffer>(spec);
	}

	AL_CORE_ASSERT(false, "Unknown RendererAPI!");
	return nullptr;
}