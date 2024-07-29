#pragma once

#include "Almond.h"

#include "Almond/Editor/EditorCamera.h"
#include "Almond/Core/Events/KeyEvent.h"

#include "Panels/TreeContentBrowserPanel.h"
#include "Panels/SettingsPanel.h"

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Almond/Editor/SceneHierarchyPanel.h"

#include "Almond/Editor/PanelManager.h"

#include "Almond/Library/UserPreferences.h"

#include <future>

#include "Almond/Editor/EditorConsolePanel.h"

namespace Almond
{
	class LibraryLayer : public Layer
	{
	public:
		LibraryLayer(const Ref<UserPreferences>& userPreferences);
		~LibraryLayer() override = default;

		void OnAttach() override;
		void OnDetach() override;
		void OnUpdate(Timestep ts) override;

		void OnImGuiRender() override;
		void OnEvent(Event& e) override;

		void OnRender2D();

		bool OnKeyPressed(const KeyPressedEvent& e);
		bool OnMouseButtonPressed(const MouseButtonPressedEvent& e);

		void OpenLibrary();
		void OpenLibrary(const std::filesystem::path& filepath);
		void CreateLibrary(const std::filesystem::path& libraryPath);
		void EmptyLibrary();
		void UpdateCurrentLibrary();
		void SaveLibrary();
		void CloseLibrary(bool unloadLibrary = true);
		void NewScene(const std::string& name = "UntitledScene");
		bool OpenScene();
		bool OpenScene(const std::filesystem::path& filepath, bool checkAutoSave);
		bool OpenScene(const AssetMetadata& assetMetadata);
		void SaveScene();
		void SaveSceneAuto();
		void SaveSceneAs();

		void OnCreateMeshFromMeshSource(const Entity& entity, const Ref<MeshSource>& meshSource);
		void SceneHierarchyInvalidMetadataCallback(Entity entity, const AssetHandle& handle);
		void SceneHierarchySetEditorCameraTransform(Entity entity);
	
	private:
		Ref<Scene> m_ActiveScene;
		Ref<Scene> m_AnimScene;

		enum class SceneState
		{
			Edit = 0, Play = 1, Pause = 2, Simulate = 3
		};
		SceneState m_SceneState = SceneState::Edit;

		// Panels
		// SceneHierarchyPanel m_SceneHierarchyPanel;
		TreeContentBrowserPanel m_TreeContentBrowserPanel;
		SettingsPanel m_SettingsPanel;
	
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
		
		void OnEntityDeleted(const Entity& e);
		
		void OnScenePlay();
		void OnSceneStop();
		void OnSceneStartSimulation();
		void OnSceneStopSimulation();
		void OnSceneTransition(const AssetHandle& scene);

		void UpdateWindowTitle(const std::string& sceneName);
		
		void UI_DrawMenubar();
		// Returns titlebar height
		float UI_DrawTitlebar();
		void UI_HandleManualWindowResize();
		bool UI_TitleBarHitTest(int x, int y) const;

		void UI_GizmosToolbar();
		void UI_CentralToolbar();
		void UI_ViewportSettings();
		void UI_DrawGizmos();
		void UI_HandleAssetDrop();

		// Popups
	
		void UI_ShowNewLibraryPopup();
		void UI_ShowLoadAutoSavePopup();
		void UI_ShowCreateAssetsFromMeshSourcePopup();
		void UI_ShowInvalidAssetMetadataPopup();
		void UI_ShowNoMeshPopup();
		void UI_ShowNoSkeletonPopup();
		void UI_ShowNoAnimationPopup();
		void UI_ShowNewScenePopup();
		void UI_ShowWelcomePopup();
		void UI_ShowAboutPopup();

		void UI_BuildAssetPackDialog();

		// Statistics Panel Rendering
		void UI_StatisticsPanel();

		float GetSnapValue();
		
		void DeleteEntity(const Entity& entity);

		void UpdateSceneRendererSettings();
		void QueueSceneTransition(const AssetHandle& scene);

		void BuildLibraryData();
		void BuildShaderPack();
		void BuildSoundBank();
		void BuildAssetPack();
		void BuildAll();

		void FocusLogPanel();
		
	private:
		Ref<UserPreferences> m_UserPreferences;
		
		Scope<PanelManager> m_PanelManager;
		Ref<EditorConsolePanel> m_ConsolePanel;
		bool m_ShowStatisticsPanel = false;

		Ref<Scene> m_RuntimeScene, m_EditorScene, m_SimulationScene, m_CurrentScene;
		Ref<SceneRenderer> m_ViewportRenderer;
		Ref<SceneRenderer> m_SecondViewportRenderer;
		Ref<SceneRenderer> m_FocusedRenderer;
		Ref<Renderer2D> m_Renderer2D;
		std::string m_SceneFilePath;

		EditorCamera m_EditorCamera;
		EditorCamera m_SecondEditorCamera;
		
		float m_AssetUpdatePerf = 0.0f;
		
		float m_LineWidth = 2.0f;

		bool m_TitleBarHovered = false;
		uint32_t m_TitleBarTargetColor;
		uint32_t m_TitleBarActiveColor;
		uint32_t m_TitleBarPreviousColor;
		bool m_AnimateTitleBarColor = true;

		glm::vec2 m_ViewportBounds[2]{};
		glm::vec2 m_SecondViewportBounds[2]{};
		int m_GizmoType = -1; // -1 = no gizmo
		int m_GizmoMode = 0; // 0 = local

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

		bool m_StartedCameraClickInViewport = false;

		bool m_ShowIcons = true;
		bool m_ShowGizmos = true;
		bool m_ShowGizmosInPlayMode = false;

		bool m_ViewportPanelMouseOver = false;
		bool m_ViewportPanelFocused = false;
		bool m_AllowViewportCameraEvents = false;

		bool m_ViewportPanel2MouseOver = false;
		bool m_ViewportPanel2Focused = false;

		bool m_ShowSecondViewport = false;

		bool m_EditorCameraInRuntime = false;

		enum class TransformationTarget { MedianPoint, IndividualOrigins };
		TransformationTarget m_MultiTransformTarget = TransformationTarget::MedianPoint;

		struct LoadAutoSavePopupData
		{
			std::string FilePath;
			std::string FilePathAuto;
		} m_LoadAutoSavePopupData;

		struct CreateNewMeshPopupData
		{
			Ref<MeshSource> MeshToCreate;
			std::string CreateStaticMeshFilenameBuffer;
			std::string CreateDynamicMeshFilenameBuffer;
			std::string CreateSkeletonFilenameBuffer;
			std::vector<std::string> CreateAnimationFilenameBuffer;
			std::string CreateGraphFilenameBuffer;
			Entity TargetEntity;

			CreateNewMeshPopupData()
			{
				CreateStaticMeshFilenameBuffer = "";
				CreateDynamicMeshFilenameBuffer = "";
				CreateSkeletonFilenameBuffer = "";
				CreateGraphFilenameBuffer = "";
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

		float m_RequiredLibraryVersion = 0.0f;
		bool m_LibraryUpdateNeeded = false;
		bool m_ShowLibraryUpdatedPopup = false;

		std::thread m_AssetPackThread;
		std::future<Ref<AssetPack>> m_AssetPackFuture;
		std::atomic<float> m_AssetPackBuildProgress = 0.0f;
		std::string m_AssetPackBuildMessage;
		bool m_BuildAllInProgress = false;
	};
};
