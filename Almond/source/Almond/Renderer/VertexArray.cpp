#include "alpch.h"
#include "VertexArray.h"

#include "Almond/Renderer/Renderer.h"
#include "Platform/OpenGL/OpenGLVertexArray.h"

using namespace Almond;

Ref<VertexArray> VertexArray::Create()
{
	switch (Renderer::GetAPI())
	{
	case RendererAPI::API::None:    AL_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
	case RendererAPI::API::OpenGL:  return CreateRef<OpenGLVertexArray>();
	}

	AL_CORE_ASSERT(false, "Unknown RendererAPI!");
	return nullptr;
}
