#include "alpch.h"
#include "RendererAPI.h"

#include "Platform/OpenGL/OpenGLRendererAPI.h"

using namespace Almond;

RendererAPI::API RendererAPI::s_API = API::OpenGL;

Scope<RendererAPI> RendererAPI::Create()
{
	switch (s_API)
	{
	case API::None:    AL_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
	case API::OpenGL:  return CreateScope<OpenGLRendererAPI>();
	}

	AL_CORE_ASSERT(false, "Unknown RendererAPI!");
	return nullptr;
}