#include "alpch.h"
#include "Renderer.h"
#include "Almond/Renderer/Renderer2D.h"

using namespace Almond;

Scope<Renderer::SceneData> Renderer::s_SceneData = CreateScope<Renderer::SceneData>();

void Renderer::Init()
{
	AL_PROFILE_FUNCTION();

	RenderCommand::Init();
	Renderer2D::Init();
}

void Renderer::Shutdown()
{
	Renderer2D::Shutdown();
}

void Renderer::OnWindowResize(const uint32_t width, const uint32_t height)
{
	RenderCommand::SetViewport(0, 0, width, height);
}

void Renderer::Submit(const Ref<Shader>& shader, const Ref<VertexArray>& vertexArray, const glm::mat4& transform)
{
	shader->Bind();
	shader->SetValue<Mat4>("u_ViewProjection", s_SceneData->ViewProjectionMatrix);
	shader->SetValue<Mat4>("u_Transform", transform);

	vertexArray->Bind();
	RenderCommand::DrawIndexed(vertexArray);
}