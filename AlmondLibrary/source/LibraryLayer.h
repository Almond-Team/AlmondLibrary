#pragma once

#include "Almond.h"

#include "Almond/Editor/EditorCamera.h"
#include "Almond/Events/KeyEvent.h"

#include "Panels/TreeContentBrowserPanel.h"
#include "Panels/SettingsPanel.h"

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Almond/Editor/SceneHierarchyPanel.h"

#include "Almond/Editor/PanelManager.h"

#include "Almond/Library/UserPreferences.h"

namespace Almond
{
	class LibraryLayer : public Layer
	{
	public:
		LibraryLayer(const Ref<UserPreferences>& userPreferences);
		virtual ~LibraryLayer() override = default;

		virtual void OnAttach() override;
		virtual void OnDetach() override;
		virtual void OnUpdate(Timestep ts) override;

		virtual void OnImGuiRender() override;
		virtual void OnEvent(Event& e) override;

		void OnRender2D();
		
		void OnCreateMeshFromMeshSource(Entity entity, Ref<MeshSource> meshSource);
		void SceneHierarchyInvalidMetadataCallback(Entity entity, AssetHandle handle);

	private:
		bool OnKeyPressed(const KeyPressedEvent& e);
		bool OnMouseButtonPressed(const MouseButtonPressedEvent& e);

		void OpenLibrary();
		void OpenLibrary(const std::filesystem::path& filepath);
<<<<<<< HEAD
		void CreateLibrary(const std::filesystem::path& libraryPath);
=======
		void CreateLibrary(std::filesystem::path projectPath);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
		void SaveLibrary();
		void CloseLibrary(bool unloadLibrary = true);
		void NewScene(const std::string& name = "UntitledScene");
		void OpenScene();
		void OpenScene(const std::filesystem::path& filepath);
		void OpenScene(const AssetMetadata& assetMetadata);
		void SaveScene();
		void SaveSceneAuto();
		void SaveSceneAs();
	
	private:
		Ref<Framebuffer> m_Framebuffer;

		Ref<Scene> m_ActiveScene;
		Ref<Scene> m_AnimScene;

		EditorCamera m_EditorCamera;
		EditorCamera m_SecondEditorCamera;

		glm::vec2 m_ViewportSize = { 0.0f, 0.0f };
		glm::vec2 m_ViewportBounds[2]{};
		glm::vec2 m_SecondViewportBounds[2]{};

		enum class SceneState
		{
			Edit = 0, Play = 1, Pause = 2, Simulate = 3
		};
		SceneState m_SceneState = SceneState::Edit;

		// Panels
		// SceneHierarchyPanel m_SceneHierarchyPanel;
		TreeContentBrowserPanel m_TreeContentBrowserPanel;
		SettingsPanel m_SettingsPanel;

		std::filesystem::path m_ViewingFilePath{};
		Ref<Texture2D> m_ViewingImage;

		// Editor resources
		Ref<Texture2D> m_IconPlay, m_IconPause, m_IconStep, m_IconStop;

<<<<<<< HEAD
=======


		
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	private:
		std::pair<float, float> GetMouseViewportSpace(bool primaryViewport);
		std::pair<glm::vec3, glm::vec3> CastRay(const EditorCamera& camera, float mx, float my);

		std::vector<std::function<void()>> m_PostSceneUpdateQueue;

		struct SelectionData
		{
			Entity Entity;
			Submesh* Mesh = nullptr;
			float Distance = 0.0f;
		};
		
		void OnEntityDeleted(Entity e);
		
		void OnScenePlay();
		void OnSceneStop();
		void OnSceneStartSimulation();
		void OnSceneStopSimulation();
		void OnSceneTransition(const std::string& scene);

		void UpdateWindowTitle(const std::string& sceneName);
		
		void UI_DrawMenubar();
		// Returns titlebar height
		float UI_DrawTitlebar();
		void UI_HandleManualWindowResize();
		bool UI_TitleBarHitTest(int x, int y) const;

		void UI_CentralToolbar();
		void UI_ViewportSettings();
		void UI_HandleAssetDrop();

		// Popups
		void UI_ShowNewLibraryPopup();
		void UI_ShowNewScenePopup();
		void UI_ShowCreateNewMeshPopup();
		void UI_ShowWelcomePopup();
		void UI_ShowAboutPopup();
		void UI_ShowInvalidAssetMetadataPopup();

		// Statistics Panel Rendering
		void UI_StatisticsPanel();
		
		void DeleteEntity(Entity entity);

		void UpdateSceneRendererSettings();
		void QueueSceneTransition(const std::string& scene);

		void BuildShaderPack();
		
	private:
		Ref<UserPreferences> m_UserPreferences;
		
		Scope<PanelManager> m_PanelManager;
		bool m_ShowStatisticsPanel = false;

		Ref<Scene> m_RuntimeScene, m_EditorScene, m_SimulationScene, m_CurrentScene;
		Ref<SceneRenderer> m_ViewportRenderer;
		Ref<SceneRenderer> m_SecondViewportRenderer;
		Ref<SceneRenderer> m_FocusedRenderer;
		Ref<Renderer2D> m_Renderer2D;
		std::string m_SceneFilePath;
		
		float m_LineWidth = 2.0f;

		bool m_TitleBarHovered = false;

		float m_SnapValue = 0.5f;
		float m_RotationSnapValue = 45.0f;
		bool m_DrawOnTopBoundingBoxes = true;

		// ImGui Tools
		bool m_ShowMetricsTool = false;
		bool m_ShowStackTool = false;
		bool m_ShowStyleEditor = false;

		bool m_StartedRightClickInViewport = false;

		bool m_ShowBoundingBoxes = false;
		bool m_ShowBoundingBoxSelectedMeshOnly = true;
		bool m_ShowBoundingBoxSubmeshes = false;

		bool m_ShowIcons = true;

		bool m_ViewportPanelMouseOver = false;
		bool m_ViewportPanelFocused = false;
		bool m_AllowViewportCameraEvents = false;

		bool m_ViewportPanel2MouseOver = false;
		bool m_ViewportPanel2Focused = false;

		bool m_ShowSecondViewport = false;

		struct CreateNewMeshPopupData
		{
			Ref<MeshSource> MeshToCreate;
			std::array<char, 256> CreateMeshFilenameBuffer;
			Entity TargetEntity;

			CreateNewMeshPopupData()
			{
				CreateMeshFilenameBuffer.fill(0);
				MeshToCreate = nullptr;
				TargetEntity = {};
			}

		} m_CreateNewMeshPopupData;

		struct InvalidAssetMetadataPopupData
		{
			AssetMetadata Metadata;
		} m_InvalidAssetMetadataPopupData;

		float m_TimeSinceLastSave = 0.0f; // time (in seconds) since scene was last saved.  Counts up only when scene is in Edit mode. If exceeds 300s then scene is automatically saved

		enum class SelectionMode
		{
			Entity = 0, SubMesh = 1
		};

		SelectionMode m_SelectionMode = SelectionMode::Entity;
	};
};
