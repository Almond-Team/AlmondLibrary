#include "alpch.h"
#include "UniformBuffer.h"

#include "Almond/Renderer/Renderer.h"
#include "Platform/OpenGL/OpenGLUniformBuffer.h"

using namespace Almond;

Ref<UniformBuffer> UniformBuffer::Create(uint32_t size, uint32_t binding)
{
	switch (Renderer::GetAPI())
	{
	case RendererAPI::API::None:    AL_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
	case RendererAPI::API::OpenGL:  return CreateRef<OpenGLUniformBuffer>(size, binding);
	}

	AL_CORE_ASSERT(false, "Unknown RendererAPI!");
	return nullptr;
}