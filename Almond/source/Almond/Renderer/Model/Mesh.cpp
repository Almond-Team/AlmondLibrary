#include "alpch.h"
#include "Mesh.h"

#include "Almond/Renderer/Renderer.h"
#include "Platform/OpenGL/OpenGLMesh.h"

using namespace Almond;

Ref<Mesh> Mesh::Create(const std::string& filepath)
{
	switch (Renderer::GetAPI())
	{
		case RendererAPI::API::None:    AL_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
		case RendererAPI::API::OpenGL:  return CreateRef<OpenGLMesh>(filepath);
	}

	AL_CORE_ASSERT(false, "Unknown RendererAPI!");
	return nullptr;
}