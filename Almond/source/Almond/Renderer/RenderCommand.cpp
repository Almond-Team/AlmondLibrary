#include "alpch.h"
#include "RenderCommand.h"

using namespace Almond;

Scope<RendererAPI> RenderCommand::s_RendererAPI = RendererAPI::Create();