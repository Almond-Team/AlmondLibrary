#pragma once

#include "Almond.h"

#include "Almond/Renderer/EditorCamera.h"
#include "Almond/Events/KeyEvent.h"

namespace Almond
{
	class LibraryLayer : public Layer
	{
	public:
		LibraryLayer();
		virtual ~LibraryLayer() = default;

		virtual void OnAttach() override;
		virtual void OnDetach() override;

		void OnUpdate(Timestep ts) override;
		virtual void OnImGuiRender() override;
		void OnEvent(Event& e) override;

	private:
		bool OnKeyPressed(KeyPressedEvent& e);
		bool OnMouseButtonPressed(MouseButtonPressedEvent& e);

		void OpenScene();
		void OpenScene(const std::filesystem::path& path);

		void OnAnimPlayStart();
		void OnAnimPlayPause();
		void OnAnimPlayStop();

		// UI Panels
		void UI_Toolbar();
	private:
		Ref<Framebuffer> m_Framebuffer;

		Ref<Scene> m_ActiveScene;
		Ref<Scene> m_AnimScene;

		EditorCamera m_EditorCamera;

		bool m_ViewportFocused = false, m_ViewportHovered = false;
		glm::vec2 m_ViewportSize = { 0.0f, 0.0f };
		glm::vec2 m_ViewportBounds[2]{};

		enum class SceneState
		{
			Show = 0, PlayAnim = 1
		};
		SceneState m_SceneState = SceneState::Show;

		// Panels
		// SceneHierarchyPanel m_SceneHierarchyPanel;
		// ContentBrowserPanel m_ContentBrowserPanel;

		// Editor resources
		Ref<Texture2D> m_IconPlay, m_IconPause, m_IconStep, m_IconStop;
	};
}
