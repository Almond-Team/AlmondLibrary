#include "alpch.h"
#include "Scene.h"

#include "Almond/Renderer/Renderer2D.h"

#include <glm/glm.hpp>

namespace Almond
{
	Scene::Scene()
	{
	}

	Scene::~Scene()
	{
	}
	
	Ref<Scene> Scene::Copy(Ref<Scene> other)
	{
		Ref<Scene> newScene = CreateRef<Scene>();

		newScene->m_ViewportWidth = other->m_ViewportWidth;
		newScene->m_ViewportHeight = other->m_ViewportHeight;

		return newScene;
	}

	void Scene::OnRuntimeStart()
	{
		m_IsRunning = true;
	}

	void Scene::OnRuntimeStop()
	{
		m_IsRunning = false;
	}

	void Scene::OnUpdateRuntime(Timestep ts)
	{
		// Render 2D
		Camera* mainCamera = nullptr;
		
		if (mainCamera)
		{
			Renderer2D::BeginScene(*mainCamera, glm::mat4());

			Renderer2D::EndScene();
		}

	}

	void Scene::OnUpdateEditor(Timestep ts, EditorCamera& camera)
	{
		// Render
		RenderScene(camera);
	}

	void Scene::OnViewportResize(uint32_t width, uint32_t height)
	{
		if (m_ViewportWidth == width && m_ViewportHeight == height)
			return;

		m_ViewportWidth = width;
		m_ViewportHeight = height;
	}

	void Scene::RenderScene(EditorCamera& camera)
	{
		Renderer2D::BeginScene(camera);

		Renderer2D::EndScene();
	}
}