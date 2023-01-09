#include "LibraryLayer.h"

#include "Almond/Utils/PlatformUtils.h"

#include "Almond/Utils/CastUtils.h"

#include <imgui/imgui.h>

#include <glm/gtc/type_ptr.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>

#include "Almond/Renderer/Image/ImageInfo.h"

namespace Almond {

	LibraryLayer::LibraryLayer()
		: Layer("LibraryLayer"), m_EditorCamera(30.0f, 1.778f, 0.1f, 1000.0f)
	{
		m_SettingsPanel.AddExternalPrograms({ {"Blender", ""}, {"Photoshop", ""} });
	}

	void LibraryLayer::OnAttach()
	{
		AL_PROFILE_FUNCTION();

		m_IconPlay = Texture2D::Create("Resources/Icons/PlayButton.png");
		m_IconPause = Texture2D::Create("Resources/Icons/PauseButton.png");
		m_IconStep = Texture2D::Create("Resources/Icons/StepButton.png");
		m_IconStop = Texture2D::Create("Resources/Icons/StopButton.png");

		FramebufferSpecification fbSpec;
		fbSpec.Attachments = { FramebufferTextureFormat::RGBA8, FramebufferTextureFormat::RED_INTEGER, FramebufferTextureFormat::Depth };
		fbSpec.Width = 1280;
		fbSpec.Height = 720;
		m_Framebuffer = Framebuffer::Create(fbSpec);

		m_ActiveScene = CreateRef<Scene>();

		const auto commandLineArgs = Application::Get().GetSpecification().CommandLineArgs;
		if (commandLineArgs.Count > 1)
		{
			const auto sceneFilePath = commandLineArgs[1];
			OpenScene(sceneFilePath);
		}

		Renderer2D::SetLineWidth(4.0f);
	}

	void LibraryLayer::OnDetach()
	{
		AL_PROFILE_FUNCTION();
	}

	void LibraryLayer::OnUpdate(Timestep ts)
	{
		AL_PROFILE_FUNCTION();

		m_ActiveScene->OnViewportResize(static_cast<uint32_t>(m_ViewportSize.x), static_cast<uint32_t>(m_ViewportSize.y));

		// Resize
		if (const auto spec = m_Framebuffer->GetSpecification();
			m_ViewportSize.x > 0.0f && m_ViewportSize.y > 0.0f && // zero sized framebuffer is invalid
			(spec.Width != static_cast<uint32_t>(m_ViewportSize.x) || spec.Height != static_cast<uint32_t>(m_ViewportSize.y)))
		{
			m_Framebuffer->Resize(static_cast<uint32_t>(m_ViewportSize.x), static_cast<uint32_t>(m_ViewportSize.y));
			m_EditorCamera.SetViewportSize(m_ViewportSize.x, m_ViewportSize.y);
		}

		// Render
		Renderer2D::ResetStats();
		m_Framebuffer->Bind();
		RenderCommand::SetClearColor({ 0.1f, 0.1f, 0.1f, 1 });
		RenderCommand::Clear();

		// Clear our entity ID attachment to -1
		m_Framebuffer->ClearAttachment(1, -1);

		m_EditorCamera.OnUpdate(ts);

		/*
		switch (m_SceneState)
		{
			case SceneState::Show:
			{
				if (m_ViewportFocused)
					m_CameraController.OnUpdate(ts);

				m_EditorCamera.OnUpdate(ts);

				m_ActiveScene->OnUpdateEditor(ts, m_EditorCamera);
				break;
			}
			case SceneState::PlayAnim:
			{
				m_EditorCamera.OnUpdate(ts);

				m_ActiveScene->OnUpdateSimulation(ts, m_EditorCamera);
				break;
			}
			case SceneState::Play:
			{
				m_ActiveScene->OnUpdateRuntime(ts);
				break;
			}
		}
		*/

		if (!m_TreeContentBrowserPanel.GetSelectedFilePath().empty())
		{
			if (m_ViewingFilePath != m_TreeContentBrowserPanel.GetSelectedFilePath())
			{
				m_ViewingFilePath = m_TreeContentBrowserPanel.GetSelectedFilePath();
				m_ViewingImage = Texture2D::Create(m_ViewingFilePath.string());
			}

			Renderer2D::BeginScene(m_EditorCamera);
			const float aspectRatio = float(m_ViewingImage->GetWidth()) / float(m_ViewingImage->GetHeight());
			const glm::mat4 scale = glm::scale(glm::mat4(1.0f), { m_ViewingImage->GetWidth() / 500.0f, m_ViewingImage->GetHeight() / 500.0f, 1.0f});
			Renderer2D::DrawQuad(scale, m_ViewingImage);
			Renderer2D::EndScene();
		}


		auto [mx, my] = ImGui::GetMousePos();
		mx -= m_ViewportBounds[0].x;
		my -= m_ViewportBounds[0].y;
		const glm::vec2 viewportSize = m_ViewportBounds[1] - m_ViewportBounds[0];
		my = viewportSize.y - my;
		const int mouseX = static_cast<int>(mx);
		const int mouseY = static_cast<int>(my);

		if (mouseX >= 0 && mouseY >= 0 && mouseX < static_cast<int>(viewportSize.x) && mouseY < static_cast<int>(viewportSize.y))
		{
			int pixelData = m_Framebuffer->ReadPixel(1, mouseX, mouseY);
			// m_HoveredEntity = pixelData == -1 ? Entity() : Entity((entt::entity)pixelData, m_ActiveScene.get());
		}

		m_Framebuffer->Unbind();
	}

	void LibraryLayer::OnImGuiRender()
	{
		AL_PROFILE_FUNCTION();

		ImGui::ShowDemoWindow();

		// Note: Switch this to true to enable dockspace
		static bool dockspaceOpen = true;
		static bool opt_fullscreen_persistant = true;
		const bool opt_fullscreen = opt_fullscreen_persistant;
		static ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_None;

		// We are using the ImGuiWindowFlags_NoDocking flag to make the parent window not dockable into,
		// because it would be confusing to have two docking targets within each others.
		ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
		if (opt_fullscreen)
		{
			const auto* viewport = ImGui::GetMainViewport();
			ImGui::SetNextWindowPos(viewport->Pos);
			ImGui::SetNextWindowSize(viewport->Size);
			ImGui::SetNextWindowViewport(viewport->ID);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
			window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
			window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;
		}

		// When using ImGuiDockNodeFlags_PassthruCentralNode, DockSpace() will render our background and handle the pass-thru hole, so we ask Begin() to not render a background.
		if (dockspace_flags & ImGuiDockNodeFlags_PassthruCentralNode)
		{
			window_flags |= ImGuiWindowFlags_NoBackground;
		}

		// Important: note that we proceed even if Begin() returns false (aka window is collapsed).
		// This is because we want to keep our DockSpace() active. If a DockSpace() is inactive, 
		// all active windows docked into it will lose their parent and become undocked.
		// We cannot preserve the docking relationship between an active window and an inactive docking, otherwise 
		// any change of dockspace/settings would lead to windows being stuck in limbo and never being visible.
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::Begin("DockSpace", &dockspaceOpen, window_flags);
		ImGui::PopStyleVar();

		if (opt_fullscreen)
			ImGui::PopStyleVar(2);

		// DockSpace
		const ImGuiIO& io = ImGui::GetIO();
		ImGuiStyle& style = ImGui::GetStyle();
		const float minWinSizeX = style.WindowMinSize.x;
		style.WindowMinSize.x = 370.0f;
		if (io.ConfigFlags & ImGuiConfigFlags_DockingEnable)
		{
			const auto dockspace_id = ImGui::GetID("DockSpace");
			ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), dockspace_flags);
		}

		style.WindowMinSize.x = minWinSizeX;

		if (ImGui::BeginMenuBar())
		{
			if (ImGui::BeginMenu("File"))
			{
				// Disabling fullscreen would allow the window to be moved to the front of other windows, 
				// which we can't undo at the moment without finer window depth/z control.
				//ImGui::MenuItem("Fullscreen", NULL, &opt_fullscreen_persistant);1

				if (ImGui::MenuItem("Open...", "Ctrl+O"))
				{
					OpenScene();
				}

				if (ImGui::MenuItem("Exit"))
				{
					Application::Get().Close();
				}

				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Edit"))
			{
				// Disabling fullscreen would allow the window to be moved to the front of other windows, 
				// which we can't undo at the moment without finer window depth/z control.
				//ImGui::MenuItem("Fullscreen", NULL, &opt_fullscreen_persistant);1

				if (ImGui::MenuItem("Preferences", "Ctrl+P"))
				{
					m_SettingsPanel.ToggleSettingsOpen();
				}

				ImGui::EndMenu();
			}

			ImGui::EndMenuBar();
		}
		
		//m_SceneHierarchyPanel.OnImGuiRender();
		m_ContentBrowserPanel.OnImGuiRender();
		m_TreeContentBrowserPanel.OnImGuiRender(m_EditorCamera);
		m_SettingsPanel.OnImGuiRender();

		ImGui::Begin("Stats");

		const auto stats = Renderer2D::GetStats();
		ImGui::Text("Renderer2D Stats:");
		ImGui::Text("Draw Calls: %d", stats.DrawCalls);
		ImGui::Text("Quads: %d", stats.QuadCount);
		ImGui::Text("Vertices: %d", stats.GetTotalVertexCount());
		ImGui::Text("Indices: %d", stats.GetTotalIndexCount());

		ImGui::End();

		// ImGui::Begin("Images");
		//
		// if(ImGui::Button("Image"))
		// {
		// 	const auto path = FileDialogs::OpenFile(FileDialogs::GetImageFilter());
		// 	m_IconPlay = Texture2D::Create(path);
		// 	ImGui::Image((ImTextureID)(uint64_t)m_IconPlay->GetRendererID(), { 50.0f, 50.0f }, { 0,0 }, { 1,1 }, { 1,1,1,1 });
		// }
		//
		// ImVec4 tintColor = ImVec4(1, 1, 1, 1);
		// const float size = 128.0f;
		// const auto icon = (m_SceneState == SceneState::Show) ? m_IconPlay : m_IconStop;
		// if (ImGui::ImageButton((ImTextureID)(uint64_t)icon->GetRendererID(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, ImVec4(0.0f, 0.0f, 0.0f, 0.0f), tintColor))
		// {
		// 	if (m_SceneState == SceneState::Show)
		// 		OnAnimPlayStart();
		// 	else if (m_SceneState == SceneState::PlayAnim)
		// 		OnAnimPlayStop();
		// }
		//
		// ImGui::End();

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{ 0, 0 });
		ImGui::Begin("Viewport");
		const auto viewportMinRegion = ImGui::GetWindowContentRegionMin();
		const auto viewportMaxRegion = ImGui::GetWindowContentRegionMax();
		const auto viewportOffset = ImGui::GetWindowPos();
		m_ViewportBounds[0] = { viewportMinRegion.x + viewportOffset.x, viewportMinRegion.y + viewportOffset.y };
		m_ViewportBounds[1] = { viewportMaxRegion.x + viewportOffset.x, viewportMaxRegion.y + viewportOffset.y };

		m_ViewportFocused = ImGui::IsWindowFocused();
		m_ViewportHovered = ImGui::IsWindowHovered();
		Application::Get().GetImGuiLayer()->BlockEvents(!m_ViewportHovered);

		ImVec2 viewportPanelSize = ImGui::GetContentRegionAvail();
		m_ViewportSize = { viewportPanelSize.x, viewportPanelSize.y };

		const uint64_t attachmentRendererID = m_Framebuffer->GetColorAttachmentRendererID();
		ImGui::Image(Utils::ToVoidPointerCast(attachmentRendererID), ImVec2{ m_ViewportSize.x, m_ViewportSize.y }, ImVec2{ 0, 1 }, ImVec2{ 1, 0 });

		/*if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CONTENT_BROWSER_ITEM"))
			{
				const auto path = static_cast<const wchar_t*>(payload->Data);
				OpenScene(ContentBrowserPanel::GetAssetsPath() / path);
			}
			ImGui::EndDragDropTarget();
		}*/

		ImGui::End();
		ImGui::PopStyleVar();

		UI_Toolbar();

		ImGui::End();
	}

	void LibraryLayer::UI_Toolbar()
	{
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 2));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(0, 0));
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
		const auto& colors = ImGui::GetStyle().Colors;
		const auto& buttonHovered = colors[ImGuiCol_ButtonHovered];
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(buttonHovered.x, buttonHovered.y, buttonHovered.z, 0.5f));
		const auto& buttonActive = colors[ImGuiCol_ButtonActive];
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(buttonActive.x, buttonActive.y, buttonActive.z, 0.5f));

		ImGui::Begin("##toolbar", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

		const bool toolbarEnabled = static_cast<bool>(m_ActiveScene);

		ImVec4 tintColor = ImVec4(1, 1, 1, 1);
		if (!toolbarEnabled)
		{
			tintColor.w = 0.5f;
		}

		const float size = ImGui::GetWindowHeight() - 4.0f;
		ImGui::SetCursorPosX((ImGui::GetWindowContentRegionMax().x * 0.5f) - (size * 0.5f));

		const bool hasPlayButton = m_SceneState == SceneState::Show;
		const bool hasPauseButton = m_SceneState != SceneState::Show;
		
		if (hasPlayButton)
		{
			const auto icon = (m_SceneState == SceneState::Show) ? m_IconPlay : m_IconStop;
			if (ImGui::ImageButton((ImTextureID)(uint64_t)icon->GetRendererID(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, ImVec4(0.0f, 0.0f, 0.0f, 0.0f), tintColor) && toolbarEnabled)
			{
				if (m_SceneState == SceneState::Show)
					OnAnimPlayStart();
				else if (m_SceneState == SceneState::PlayAnim)
					OnAnimPlayStop();
			}
		}

		if (hasPauseButton)
		{
			bool isPaused = m_ActiveScene->IsPaused();
			ImGui::SameLine();
			{
				Ref<Texture2D> icon = m_IconPause;
				if (ImGui::ImageButton((ImTextureID)(uint64_t)icon->GetRendererID(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, ImVec4(0.0f, 0.0f, 0.0f, 0.0f), tintColor) && toolbarEnabled)
				{
					m_ActiveScene->SetPaused(!isPaused);
				}
			}

			// Step button
			if (isPaused)
			{
				ImGui::SameLine();
				{
					Ref<Texture2D> icon = m_IconStep;
					bool isPaused = m_ActiveScene->IsPaused();
					if (ImGui::ImageButton((ImTextureID)(uint64_t)icon->GetRendererID(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, ImVec4(0.0f, 0.0f, 0.0f, 0.0f), tintColor) && toolbarEnabled)
					{
						
					}
				}
			}
		}
		
		ImGui::PopStyleVar(2);
		ImGui::PopStyleColor(3);
		ImGui::End();
	}

	void LibraryLayer::OnEvent(Event& e)
	{
		if (m_SceneState == SceneState::Show)
		{
			m_EditorCamera.OnEvent(e);
		}

		EventDispatcher dispatcher(e);
		dispatcher.Dispatch<KeyPressedEvent>(AL_BIND_EVENT_FN(LibraryLayer::OnKeyPressed));
		dispatcher.Dispatch<MouseButtonPressedEvent>(AL_BIND_EVENT_FN(LibraryLayer::OnMouseButtonPressed));
	}

	bool LibraryLayer::OnKeyPressed(KeyPressedEvent& e)
	{
		// Shortcuts
		if (e.IsRepeat())
			return false;

		const bool control = Input::IsKeyPressed(Key::LeftControl) || Input::IsKeyPressed(Key::RightControl);
		const bool shift = Input::IsKeyPressed(Key::LeftShift) || Input::IsKeyPressed(Key::RightShift);

		switch (e.GetKeyCode())
		{
			case Key::O:
			{
				if (control)
					OpenScene();

				break;
			}
		}

		return false;
	}

	bool LibraryLayer::OnMouseButtonPressed(MouseButtonPressedEvent& e)
	{
		if (e.GetMouseButton() == Mouse::ButtonLeft)
		{
			if (m_ViewportHovered && !Input::IsKeyPressed(Key::LeftAlt))
				return true;
				// m_SceneHierarchyPanel.SetSelectedEntity(m_HoveredEntity);
		}
		return false;
	}

	void LibraryLayer::OpenScene()
	{
		const std::string filepath = FileDialogs::OpenFile("Almond Scene (*.almond)\0*.almond\0");
		if (!filepath.empty())
			OpenScene(filepath);
	}

	void LibraryLayer::OpenScene(const std::filesystem::path& path)
	{
		if (m_SceneState != SceneState::Show)
			OnAnimPlayStop();
	}

	void LibraryLayer::OnAnimPlayStart()
	{
		m_SceneState = SceneState::PlayAnim;

		m_ActiveScene = Scene::Copy(m_AnimScene);
		m_ActiveScene->OnRuntimeStart();

		// m_SceneHierarchyPanel.SetContext(m_ActiveScene);
	}

	void LibraryLayer::OnAnimPlayStop()
	{
		AL_CORE_ASSERT(m_SceneState == SceneState::Show)

		if (m_SceneState == SceneState::Show)
			m_ActiveScene->OnRuntimeStop();

		m_SceneState = SceneState::Show;

		m_ActiveScene = m_AnimScene;

		// m_SceneHierarchyPanel.SetContext(m_ActiveScene);
	}

	void LibraryLayer::OnAnimPlayPause()
	{
		if (m_SceneState == SceneState::Show)
			return;

		m_ActiveScene->SetPaused(true);
	}
}
