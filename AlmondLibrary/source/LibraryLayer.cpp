#include "LibraryLayer.h"

#include "imgui_internal.h"
#include "Almond/ImGui/ImGui.h"

#include "Almond/Core/Version.h"
#include "Almond/Renderer/Renderer2D.h"
#include "Almond/Renderer/ShaderPack.h"
#include "Almond/Editor/AssetEditorPanel.h"
#include "Almond/Editor/SelectionManager.h"
#include "Almond/Editor/ECSDebugPanel.h"
#include "Almond/Audio/Editor/AudioEventsEditor.h"

#include "Almond/Core/Events/EditorEvents.h"

#include "Almond/Library/Library.h"
#include "Almond/Library/LibrarySerializer.h"

#include <filesystem>
#include <ranges>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/matrix_decompose.hpp>
#undef GLM_ENABLE_EXPERIMENTAL

#include <glm/gtc/type_ptr.hpp>

#include "Almond/Asset/AnimationAssetSerializer.h"
#include "Almond/Physics/PhysicsSystem.h"
#include "Almond/Physics/PhysicsLayer.h"
#include "Almond/Utils/FileSystem.h"
#include "Almond/Audio/AudioEngine.h"

#include "Panels/PhysicsStatsPanel.h"
#include "Panels/AssetManagerPanel.h"
#include "Panels/MaterialsPanel.h"
#include "Panels/SceneRendererPanel.h"
#include "Panels/ContentBrowserPanel.h"
#include "Panels/LibrarySettingsWindow.h"

#include "Almond/Renderer/RendererAPI.h"

#include "Almond/Audio/AudioEvents/AudioCommandRegistry.h"

#include "Almond/Debug/Profiler.h"
#include "Almond/Editor/EditorApplicationSettings.h"
#include "Almond/Editor/EditorConsolePanel.h"
#include "Almond/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphAsset.h"
#include "Almond/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphNodeEditorModel.h"
#include "Almond/ImGui/ImGuizmo.h"
#include "Almond/Renderer/RendererStats.h"

#include "Almond/Serialization/AssetPack.h"
#include "Almond/Serialization/TextureRuntimeSerializer.h"

#include "GLFW/include/GLFW/glfw3.h"
#include "Panels/PhysicsCapturesPanel.h"

namespace Almond
{
#define MAX_LIBRARY_NAME_LENGTH 255
#define MAX_LIBRARY_FILEPATH_LENGTH 512

    static char* s_LibraryNameBuffer = new char[MAX_LIBRARY_NAME_LENGTH];
    static char* s_OpenLibraryFilePathBuffer = new char[MAX_LIBRARY_FILEPATH_LENGTH];
    static char* s_NewLibraryFilePathBuffer = new char[MAX_LIBRARY_FILEPATH_LENGTH];

#define SCENE_HIERARCHY_PANEL_ID "SceneHierarchyPanel"
#define ECS_DEBUG_PANEL_ID "ECSDebugPanel"
#define CONSOLE_PANEL_ID "EditorConsolePanel"
#define CONTENT_BROWSER_PANEL_ID "ContentBrowserPanel"
#define LIBRARY_SETTINGS_PANEL_ID "LibrarySettingsPanel"
#define PHYSICS_DEBUG_PANEL_ID "PhysicsDebugPanel"
#define ASSET_MANAGER_PANEL_ID "AssetManagerPanel"
#define MATERIALS_PANEL_ID "MaterialsPanel"
#define AUDIO_EVENTS_EDITOR_PANEL_ID "AudioEventsEditor"
#define APPLICATION_SETTINGS_PANEL_ID "ApplicationSettingsPanel"
#define SCENE_RENDERER_PANEL_ID "SceneRendererPanel"
#define PHYSICS_CAPTURES_PANEL_ID "PhysicsCapturesPanel"

    LibraryLayer::LibraryLayer(const Ref<UserPreferences>& userPreferences)
        : m_UserPreferences(userPreferences), m_EditorCamera(45.0f, 1280.0f, 720.0f, 0.1f, 1000.0f),
          m_SecondEditorCamera(45.0f, 1280.0f, 720.0f, 0.1f, 1000.0f)
    {
        for (auto it = m_UserPreferences->RecentLibraries.begin(); it != m_UserPreferences->RecentLibraries.end();)
        {
            if (!std::filesystem::exists(it->second.FilePath))
            {
                it = m_UserPreferences->RecentLibraries.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }

    void LibraryLayer::OnAttach()
    {
        memset(s_LibraryNameBuffer, 0, MAX_LIBRARY_NAME_LENGTH);
        memset(s_OpenLibraryFilePathBuffer, 0, MAX_LIBRARY_FILEPATH_LENGTH);
        memset(s_NewLibraryFilePathBuffer, 0, MAX_LIBRARY_FILEPATH_LENGTH);

        // Should we ever want to actually show editor layer panels in Almond::Runtime
        // then these lines need to be added to RuntimeLayer::Attach()
        EditorResources::Init();

        /////////// Configure Panels ///////////
        m_PanelManager = CreateScope<PanelManager>();

        Ref<SceneHierarchyPanel> sceneHierarchyPanel = m_PanelManager->AddPanel<SceneHierarchyPanel>(
            PanelCategory::View, SCENE_HIERARCHY_PANEL_ID, "Scene Hierarchy", true, m_EditorScene,
            SelectionContext::Scene);
        sceneHierarchyPanel->SetEntityDeletedCallback([this](const Entity& entity) { OnEntityDeleted(entity); });
        sceneHierarchyPanel->SetMeshAssetConvertCallback([this](const Entity& entity, const Ref<MeshSource>& meshSource)
        {
            OnCreateMeshFromMeshSource(entity, meshSource);
        });
        sceneHierarchyPanel->SetInvalidMetadataCallback([this](const Entity& entity, const AssetHandle& handle)
        {
            SceneHierarchyInvalidMetadataCallback(entity, handle);
        });
        sceneHierarchyPanel->AddEntityContextMenuPlugin([this](const Entity& entity)
        {
            SceneHierarchySetEditorCameraTransform(entity);
        });

        Ref<ContentBrowserPanel> contentBrowser = m_PanelManager->AddPanel<ContentBrowserPanel>(
            PanelCategory::View, CONTENT_BROWSER_PANEL_ID, "Content Browser", true);
        contentBrowser->RegisterItemActivateCallbackForType(AssetType::Scene, [this](const AssetMetadata& metadata)
        {
            OpenScene(metadata);
        });

        contentBrowser->RegisterItemActivateCallbackForType(AssetType::ScriptFile, [this](const AssetMetadata& metadata)
        {
            FileSystem::OpenExternally(Library::GetEditorAssetManager()->GetFileSystemPath(metadata));
        });

        m_PanelManager->AddPanel<LibrarySettingsWindow>(PanelCategory::Edit, LIBRARY_SETTINGS_PANEL_ID,
                                                        "Library Settings", false);
        m_PanelManager->AddPanel<AudioEventsEditor>(PanelCategory::Edit, AUDIO_EVENTS_EDITOR_PANEL_ID, "Audio Events",
                                                    false);
        m_PanelManager->AddPanel<SettingsPanel>(PanelCategory::Edit, APPLICATION_SETTINGS_PANEL_ID,
                                                "Application Settings", false);
        m_PanelManager->AddPanel<ECSDebugPanel>(PanelCategory::View, ECS_DEBUG_PANEL_ID, "ECS Debug", false,
                                                m_EditorScene);
        m_ConsolePanel = m_PanelManager->AddPanel<EditorConsolePanel>(PanelCategory::View, CONSOLE_PANEL_ID, "Log",
                                                                      true);
        m_PanelManager->AddPanel<MaterialsPanel>(PanelCategory::View, MATERIALS_PANEL_ID, "Materials", true);
        m_PanelManager->AddPanel<
            PhysicsStatsPanel>(PanelCategory::View, PHYSICS_DEBUG_PANEL_ID, "Physics Stats", false);
        m_PanelManager->AddPanel<
            AssetManagerPanel>(PanelCategory::View, ASSET_MANAGER_PANEL_ID, "Asset Manager", false);
        m_PanelManager->AddPanel<PhysicsCapturesPanel>(PanelCategory::View, PHYSICS_CAPTURES_PANEL_ID,
                                                       "Physics Captures", false);

        Ref<SceneRendererPanel> sceneRendererPanel = m_PanelManager->AddPanel<SceneRendererPanel>(
            PanelCategory::View, SCENE_RENDERER_PANEL_ID, "Scene Renderer", true);

        ////////////////////////////////////////////////////////

        m_Renderer2D = Ref<Renderer2D>::Create();

        if (!m_UserPreferences->StartupLibrary.empty())
        {
            OpenLibrary(m_UserPreferences->StartupLibrary);
        }
        else
        {
            AL_CORE_VERIFY(false, "No library provided!")
        }

        if (!Library::GetActive())
        {
            EmptyLibrary();
        }

        if (false)
        {
            Ref<AssetPack> assetPack = AssetPack::LoadActiveLibrary();
            Ref<Scene> scene = assetPack->LoadScene(461541584939857254);
            m_CurrentScene = scene;
            m_EditorScene = scene;
            // NOTE(Peter): We set the scene context to nullptr here to make sure all old script entities have been destroyed
            Application::Get().SetCurrentScene(nullptr);

            UpdateWindowTitle(scene->GetName());
            m_PanelManager->SetSceneContext(m_EditorScene);
            Application::Get().SetCurrentScene(m_EditorScene);
            MiniAudioEngine::SetSceneContext(m_EditorScene);
            AssetEditorPanel::SetSceneContext(m_EditorScene);
        }

        //AssetManager::UnloadAllAssetPacks();
        //AssetManager::AddAssetPack(assetPack);

        m_ViewportRenderer = Ref<SceneRenderer>::Create(m_CurrentScene);
        m_SecondViewportRenderer = Ref<SceneRenderer>::Create(m_CurrentScene);
        m_FocusedRenderer = m_ViewportRenderer;
        sceneRendererPanel->SetContext(m_FocusedRenderer);

        AssetEditorPanel::RegisterDefaultEditors();

        m_Renderer2D->SetLineWidth(m_LineWidth);
        m_ViewportRenderer->SetLineWidth(m_LineWidth);
        UpdateSceneRendererSettings();

        if (m_UserPreferences->ShowWelcomeScreen)
            UI_ShowWelcomePopup();
    }

    void LibraryLayer::OnDetach()
    {
        EditorResources::Shutdown();
        CloseLibrary(false);
        AssetEditorPanel::UnregisterAllEditors();
    }

    void LibraryLayer::OnScenePlay()
    {
        SelectionManager::DeselectAll();

        m_ViewportRenderer->GetOptions().ShowGrid = false;

        m_SceneState = SceneState::Play;

        m_RuntimeScene = Ref<Scene>::Create();
        m_EditorScene->CopyTo(m_RuntimeScene);
        m_RuntimeScene->SetSceneTransitionCallback([this](const AssetHandle& scene) { QueueSceneTransition(scene); });
        Application::Get().SetCurrentScene(m_RuntimeScene);
        AssetEditorPanel::SetSceneContext(m_RuntimeScene);
        m_ViewportRenderer->GetOptions().ShowGrid = false;
        m_RuntimeScene->OnRuntimeStart();
        m_PanelManager->SetSceneContext(m_RuntimeScene);
        m_CurrentScene = m_RuntimeScene;
    }

    void LibraryLayer::OnSceneStop()
    {
        SelectionManager::DeselectAll();

        m_ViewportRenderer->GetOptions().ShowGrid = true;

        m_RuntimeScene->OnRuntimeStop();
        m_SceneState = SceneState::Edit;
        m_ViewportRenderer->SetOpacity(1.0f);
        m_ViewportRenderer->GetOptions().ShowGrid = true;
        Input::SetCursorMode(CursorMode::Normal);

        // Unload runtime scene
        m_RuntimeScene = nullptr;

        Application::Get().SetCurrentScene(m_EditorScene);
        AssetEditorPanel::SetSceneContext(m_EditorScene);
        MiniAudioEngine::SetSceneContext(m_EditorScene);
        m_PanelManager->SetSceneContext(m_EditorScene);
        m_CurrentScene = m_EditorScene;
    }

    void LibraryLayer::OnSceneStartSimulation()
    {
        SelectionManager::DeselectAll();

        m_SceneState = SceneState::Simulate;

        m_SimulationScene = Ref<Scene>::Create();
        m_EditorScene->CopyTo(m_SimulationScene);

        AssetEditorPanel::SetSceneContext(m_SimulationScene);
        m_SimulationScene->OnSimulationStart();
        m_PanelManager->SetSceneContext(m_SimulationScene);
        m_CurrentScene = m_SimulationScene;
    }

    void LibraryLayer::OnSceneStopSimulation()
    {
        SelectionManager::DeselectAll();

        m_SimulationScene->OnSimulationStop();
        m_SceneState = SceneState::Edit;
        m_SimulationScene = nullptr;
        AssetEditorPanel::SetSceneContext(m_EditorScene);

        m_PanelManager->SetSceneContext(m_EditorScene);
        m_CurrentScene = m_EditorScene;
    }

    void LibraryLayer::QueueSceneTransition(const AssetHandle& scene)
    {
        m_PostSceneUpdateQueue.emplace_back([this, scene]() { OnSceneTransition(scene); });
    }

    void LibraryLayer::BuildLibraryData()
    {
        if (!Library::GetActive())
            AL_CORE_VERIFY(false); // TODO

        AL_CONSOLE_LOG_INFO("Building Project Data...");

        Ref<Project> library = Library::GetActive();
        LibrarySerializer serializer(library);
        std::filesystem::path path = Library::GetActiveAssetDirectory() / "Library.adat";
        if (serializer.SerializeRuntime(path))
        {
            AL_CONSOLE_LOG_INFO("Successfully built Library Data ({})", path.string());
        }
        else
        {
            AL_CONSOLE_LOG_ERROR("Failed to build Library Data.");
        }
    }

    void LibraryLayer::BuildShaderPack()
    {
        AL_CONSOLE_LOG_INFO("Building Shader Pack...");
        const char* ShaderPackPath = "Resources/ShaderPack.asp";
        ShaderPack::CreateFromLibrary(Renderer::GetShaderLibrary(), ShaderPackPath);
        AL_CONSOLE_LOG_INFO("Successfully built Shader Pack ({})", ShaderPackPath);
    }

    void LibraryLayer::BuildSoundBank()
    {
        const std::filesystem::path SoundBankPath = Library::GetActiveAssetDirectory() / "SoundBank.asb";
        if (MiniAudioEngine::BuildSoundBank(SoundBankPath))
        {
            AL_CONSOLE_LOG_INFO("Successfully built Sound Bank ({})", SoundBankPath);
        }
        else
        {
            AL_CONSOLE_LOG_ERROR("Failed to build Sound Bank.");
        }
    }

    static Ref<AssetPack> CreateAssetPack(std::atomic<float>& progress)
    {
        return AssetPack::CreateFromActiveLibrary(progress);
    }

    void LibraryLayer::BuildAssetPack()
    {
        AL_CONSOLE_LOG_INFO("Building Asset Pack...");

        m_AssetPackBuildProgress = 0.0f;

        std::packaged_task<Ref<AssetPack>()> task([this]()
        {
            return AssetPack::CreateFromActiveLibrary(m_AssetPackBuildProgress);
        });

        m_AssetPackFuture = task.get_future();
        m_AssetPackThread = std::thread(std::move(task));

        m_ConsolePanel->SetProgress("Building Asset Pack", 0.0f);
    }

    void LibraryLayer::BuildAll()
    {
        AL_CONSOLE_LOG_INFO("Build All started...");
        m_BuildAllInProgress = true;
        BuildLibraryData();
        BuildShaderPack();
        BuildSoundBank();
        BuildAssetPack();

        if (!m_AssetPackThread.joinable())
        {
            AL_CONSOLE_LOG_INFO("Build All complete.");
            m_BuildAllInProgress = false;
        }
    }

    void LibraryLayer::FocusLogPanel()
    {
        m_ConsolePanel->Focus();
    }

    void LibraryLayer::OnSceneTransition(const AssetHandle& scene)
    {
        Ref<Scene> newScene = Ref<Scene>::Create();
        SceneSerializer serializer(newScene);

        std::filesystem::path scenePath = Library::GetEditorAssetManager()->GetMetadata(scene).FilePath;

        if (serializer.Deserialize((Library::GetActiveAssetDirectory() / scenePath).string()))
        {
            newScene->SetViewportBounds(static_cast<uint32_t>(m_ViewportBounds[0].x), static_cast<uint32_t>(m_ViewportBounds[0].y), static_cast<uint32_t>(m_ViewportBounds[1].x), static_cast<uint32_t>(m_ViewportBounds[1].y));

            m_RuntimeScene->OnRuntimeStop();

            SelectionManager::DeselectAll();

            m_RuntimeScene = newScene;
            m_RuntimeScene->SetSceneTransitionCallback(
                [this](const AssetHandle& scene) { QueueSceneTransition(scene); });
            Application::Get().SetCurrentScene(m_RuntimeScene);
            AssetEditorPanel::SetSceneContext(m_RuntimeScene);
            m_RuntimeScene->OnRuntimeStart();
            m_PanelManager->SetSceneContext(m_RuntimeScene);
            m_CurrentScene = m_RuntimeScene;
        }
        else
        {
            AL_CORE_ERROR("Could not deserialize scene {0}", scene);
        }
    }

    void LibraryLayer::UpdateWindowTitle(const std::string& sceneName)
    {
        const std::string title = std::format("{0} ({1}) - Hazelnut {2}", sceneName, Library::GetActive()->GetConfig().Name, AL_VERSION);
        Application::Get().GetWindow().SetTitle(title);
    }

    void LibraryLayer::UI_DrawMenubar()
    {
        const ImRect menuBarRect = {
            ImGui::GetCursorPos(), {ImGui::GetContentRegionAvail().x, ImGui::GetFrameHeightWithSpacing()}
        };

        ImGui::BeginGroup();

        if (UI::BeginMenuBar(menuBarRect))
        {
            bool menuOpen = ImGui::IsPopupOpen("##menubar", ImGuiPopupFlags_AnyPopupId);

            if (menuOpen)
            {
                const ImU32 colActive = UI::ColorWithSaturation(Colors::Theme::accent, 0.5f);
                ImGui::PushStyleColor(ImGuiCol_Header, colActive);
                ImGui::PushStyleColor(ImGuiCol_HeaderHovered, colActive);
            }

            auto popItemHighlight = [&menuOpen]
            {
                if (menuOpen)
                {
                    ImGui::PopStyleColor(3);
                    menuOpen = false;
                }
            };

            auto pushDarkTextIfActive = [](const char* menuName)
            {
                if (ImGui::IsPopupOpen(menuName))
                {
                    ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::backgroundDark);
                    return true;
                }
                return false;
            };

            constexpr ImU32 colHovered = IM_COL32(0, 0, 0, 80);

            {
                bool colourPushed = pushDarkTextIfActive("File");

                if (ImGui::BeginMenu("File"))
                {
                    popItemHighlight();
                    colourPushed = false;

                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, colHovered);

                    if (ImGui::MenuItem("Create Library..."))
                    {
                        UI_ShowNewLibraryPopup();
                    }
                    if (ImGui::MenuItem("Open Library...", "Ctrl+O"))
                    {
                        OpenLibrary();
                    }
                    if (ImGui::BeginMenu("Open Recent"))
                    {
                        size_t i = 0;
                        for (auto it = m_UserPreferences->RecentLibraries.begin(); it != m_UserPreferences->
                             RecentLibraries.end(); ++it)
                        {
                            if (i > 10) break;

                            if (ImGui::MenuItem(it->second.Name.c_str()))
                            {
                                // stash filepath away and defer actual opening of library until it is "safe" to do so
                                strcpy(s_OpenLibraryFilePathBuffer, it->second.FilePath.data());

                                RecentLibrary libraryEntry;
                                libraryEntry.Name = it->second.Name;
                                libraryEntry.FilePath = it->second.FilePath;
                                libraryEntry.LastOpened = time(nullptr);

                                it = m_UserPreferences->RecentLibraries.erase(it);

                                m_UserPreferences->RecentLibraries[libraryEntry.LastOpened] = libraryEntry;

                                UserPreferencesSerializer preferencesSerializer(m_UserPreferences);
                                preferencesSerializer.Serialize(m_UserPreferences->FilePath);

                                break;
                            }

                            i++;
                        }
                        ImGui::EndMenu();
                    }
                    if (ImGui::MenuItem("Save Library"))
                    {
                        SaveLibrary();
                    }
                    ImGui::Separator();
                    if (ImGui::MenuItem("New Scene"))
                    {
                        UI_ShowNewScenePopup();
                    }
                    if (ImGui::MenuItem("Save Scene", "Ctrl+S"))
                    {
                        SaveScene();
                    }
                    if (ImGui::MenuItem("Save Scene As...", "Ctrl+Shift+S"))
                    {
                        SaveSceneAs();
                    }

                    ImGui::Separator();
                    if (ImGui::MenuItem("Build All"))
                    {
                        FocusLogPanel();
                        BuildAll();
                    }
                    if (ImGui::BeginMenu("Build"))
                    {
                        if (ImGui::MenuItem("Build Library Data"))
                        {
                            FocusLogPanel();
                            BuildLibraryData();
                        }

                        if (ImGui::MenuItem("Build Shader Pack"))
                        {
                            FocusLogPanel();
                            BuildShaderPack();
                        }

                        if (ImGui::MenuItem("Build Sound Bank"))
                        {
                            FocusLogPanel();
                            BuildSoundBank();
                        }

                        if (ImGui::MenuItem("Build Asset Pack"))
                        {
                            FocusLogPanel();
                            BuildAssetPack();
                        }

                        ImGui::EndMenu();
                    }

                    ImGui::Separator();
                    if (ImGui::MenuItem("Exit", "Alt + F4"))
                    {
                        Application::Get().Close();
                    }

                    ImGui::PopStyleColor();
                    ImGui::EndMenu();
                }

                if (colourPushed)
                {
                    ImGui::PopStyleColor();
                }
            }

            {
                bool colourPushed = pushDarkTextIfActive("Edit");

                if (ImGui::BeginMenu("Edit"))
                {
                    popItemHighlight();
                    colourPushed = false;

                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, colHovered);

                    for (auto& panelData : m_PanelManager->GetPanels(PanelCategory::Edit) | std::views::values)
                    {
                        ImGui::MenuItem(panelData.Name, nullptr, &panelData.IsOpen);
                    }

                    ImGui::Separator();

                    ImGui::MenuItem("Second Viewport", nullptr, &m_ShowSecondViewport);

                    ImGui::PopStyleColor();
                    ImGui::EndMenu();
                }

                if (colourPushed)
                {
                    ImGui::PopStyleColor();
                }
            }

            {
                bool colourPushed = pushDarkTextIfActive("View");

                if (ImGui::BeginMenu("View"))
                {
                    popItemHighlight();
                    colourPushed = false;

                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, colHovered);

                    for (auto& [id, panelData] : m_PanelManager->GetPanels(PanelCategory::View))
                    {
                        if (ImGui::MenuItem(panelData.Name, nullptr, &panelData.IsOpen))
                            m_PanelManager->Serialize();
                    }

                    ImGui::MenuItem("Statistics", nullptr, &m_ShowStatisticsPanel);

                    Ref<PhysicsCaptureManager> captureManager = PhysicsSystem::GetAPI()->GetCaptureManager();
                    if (ImGui::MenuItem("Recent Physics Capture", nullptr, nullptr, captureManager != nullptr))
                        captureManager->OpenRecentCapture();

                    ImGui::PopStyleColor();
                    ImGui::EndMenu();
                }

                if (colourPushed)
                    ImGui::PopStyleColor();
            }

            {
                bool colourPushed = pushDarkTextIfActive("Tools");

                if (ImGui::BeginMenu("Tools"))
                {
                    popItemHighlight();
                    colourPushed = false;

                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, colHovered);

                    ImGui::MenuItem("ImGui Metrics Tool", nullptr, &m_ShowMetricsTool);
                    ImGui::MenuItem("ImGui Stack Tool", nullptr, &m_ShowStackTool);
                    ImGui::MenuItem("ImGui Style Editor", nullptr, &m_ShowStyleEditor);

                    ImGui::Separator();

                    if (ImGui::MenuItem("Unload Current Sound Bank"))
                        MiniAudioEngine::UnloadCurrentSoundBank();

                    ImGui::PopStyleColor();
                    ImGui::EndMenu();
                }

                if (colourPushed)
                    ImGui::PopStyleColor();
            }

            {
                bool colourPushed = pushDarkTextIfActive("Help");

                if (ImGui::BeginMenu("Help"))
                {
                    popItemHighlight();
                    colourPushed = false;

                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, colHovered);

                    if (ImGui::MenuItem("About"))
                        UI_ShowAboutPopup();

                    ImGui::PopStyleColor();
                    ImGui::EndMenu();
                }

                if (colourPushed)
                    ImGui::PopStyleColor();
            }

            if (menuOpen)
            {
                ImGui::PopStyleColor(2);
            }
        }
        UI::EndMenuBar();

        ImGui::EndGroup();
    }

    float LibraryLayer::UI_DrawTitlebar()
    {
        constexpr float titlebarHeight = 57.0f;
        const ImVec2 windowPadding = ImGui::GetCurrentWindow()->WindowPadding;

        ImGui::SetCursorPos(ImVec2(windowPadding.x, windowPadding.y));
        const ImVec2 titlebarMin = ImGui::GetCursorScreenPos();
        const ImVec2 titlebarMax = {
            ImGui::GetCursorScreenPos().x + ImGui::GetWindowWidth() - windowPadding.y * 2.0f,
            ImGui::GetCursorScreenPos().y + titlebarHeight
        };
        auto* drawList = ImGui::GetWindowDrawList();
        drawList->AddRectFilled(titlebarMin, titlebarMax, Colors::Theme::titlebar);

        constexpr float c_AnimationTime = 0.15f;
        static float s_CurrentAnimationTimer = c_AnimationTime;

        if (m_AnimateTitleBarColor)
        {
            float animationPercentage = 1.0f - (s_CurrentAnimationTimer / c_AnimationTime);

            s_CurrentAnimationTimer -= Application::Get().GetTimestep();

            auto activeColor = ImColor(m_TitleBarTargetColor).Value;
            auto prevColor = ImColor(m_TitleBarPreviousColor).Value;

            float r = std::lerp(prevColor.x, activeColor.x, animationPercentage);
            float g = std::lerp(prevColor.y, activeColor.y, animationPercentage);
            float b = std::lerp(prevColor.z, activeColor.z, animationPercentage);

            m_TitleBarActiveColor = IM_COL32(r * 255.0f, g * 255.0f, b * 255.0f, 255.0f);

            if (s_CurrentAnimationTimer <= 0.0f)
            {
                s_CurrentAnimationTimer = c_AnimationTime;
                m_TitleBarActiveColor = m_TitleBarTargetColor;
                m_AnimateTitleBarColor = false;
            }
        }

        drawList->AddRectFilledMultiColor(titlebarMin, ImVec2(titlebarMin.x + 380.0f, titlebarMax.y),
                                          m_TitleBarActiveColor, Colors::Theme::titlebar, Colors::Theme::titlebar,
                                          m_TitleBarActiveColor);


        // Logo
        {
            const int logoWidth = EditorResources::AlmondLogoTexture->GetWidth();
            const int logoHeight = EditorResources::AlmondLogoTexture->GetHeight();
            const ImVec2 logoOffset(14.0f + windowPadding.x, 6.0f + windowPadding.y);
            const ImVec2 logoRectStart = {
                ImGui::GetItemRectMin().x + logoOffset.x, ImGui::GetItemRectMin().y + logoOffset.y
            };
            const ImVec2 logoRectMax = {logoRectStart.x + logoWidth, logoRectStart.y + logoHeight};
            drawList->AddImage(UI::GetTextureID(EditorResources::AlmondLogoTexture), logoRectStart, logoRectMax);
        }

        ImGui::BeginHorizontal("Titlebar", {
                                   ImGui::GetWindowWidth() - windowPadding.y * 2.0f, ImGui::GetFrameHeightWithSpacing()
                               });

        static float moveOffsetX;
        static float moveOffsetY;
        const float w = ImGui::GetContentRegionAvail().x;
        const float buttonsAreaWidth = 94;

        // Title bar drag area

        // On Windows we hook into the GLFW win32 window internals
#ifdef AL_PLATFORM_WINDOWS

        ImGui::InvisibleButton("##titleBarDragZone", ImVec2(w - buttonsAreaWidth, titlebarHeight));
        m_TitleBarHovered = ImGui::IsItemHovered() && (Input::GetCursorMode() != CursorMode::Locked);

#else
		auto* rootWindow = ImGui::GetCurrentWindow()->RootWindow;
		const float windowWidth = (int)rootWindow->RootWindow->Size.x;

		if (ImGui::InvisibleButton("##titleBarDragZone", ImVec2(w - buttonsAreaWidth, titlebarHeight), ImGuiButtonFlags_PressedOnClick))
		{
			ImVec2 point = ImGui::GetMousePos();
			ImRect rect = rootWindow->Rect();
			// Calculate the difference between the cursor pos and window pos
			moveOffsetX = point.x - rect.Min.x;
			moveOffsetY = point.y - rect.Min.y;

		}

		if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && ImGui::IsItemHovered())
		{
			auto* window = static_cast<GLFWwindow*>(Application::Get().GetWindow().GetNativeWindow());
			bool maximized = (bool)glfwGetWindowAttrib(window, GLFW_MAXIMIZED);
			if (maximized)
				glfwRestoreWindow(window);
			else
				Application::Get().GetWindow().Maximize();
		}
		else if (ImGui::IsItemActive())
		{
			// TODO: move this stuff to a better place, like Window class
			if (ImGui::IsMouseDragging(ImGuiMouseButton_Left))
			{
				auto* window = static_cast<GLFWwindow*>(Application::Get().GetWindow().GetNativeWindow());
				int maximized = glfwGetWindowAttrib(window, GLFW_MAXIMIZED);
				if (maximized)
				{
					glfwRestoreWindow(window);

					int newWidth, newHeight;
					glfwGetWindowSize(window, &newWidth, &newHeight);

					// Offset position proportionally to mouse position on titlebar
					// This ensures we dragging window relatively to cursor position on titlebar
					// correctly when window size changes
					if (windowWidth - (float)newWidth > 0.0f)
						moveOffsetX *= (float)newWidth / windowWidth;
				}

				ImVec2 point = ImGui::GetMousePos();
				glfwSetWindowPos(window, point.x - moveOffsetX, point.y - moveOffsetY);

			}
		}
#endif

        // Draw Menubar
        ImGui::SuspendLayout();
        {
            ImGui::SetItemAllowOverlap();
            const float logoOffset = 16.0f * 2.0f + 41.0f + windowPadding.x;
            ImGui::SetCursorPos(ImVec2(logoOffset, 4.0f));
            UI_DrawMenubar();

            if (ImGui::IsItemHovered())
                m_TitleBarHovered = false;
        }

        const float menuBarRight = ImGui::GetItemRectMax().x - ImGui::GetCurrentWindow()->Pos.x;

        // Library name
        {
            UI::ScopedColor textColour(ImGuiCol_Text, Colors::Theme::textDarker);
            UI::ScopedColor border(ImGuiCol_Border, IM_COL32(40, 40, 40, 255));

            const std::string title = Library::GetActive()->GetConfig().Name;
            const ImVec2 textSize = ImGui::CalcTextSize(title.c_str());
            const float rightOffset = ImGui::GetWindowWidth() / 5.0f;
            ImGui::SameLine();
            ImGui::SetCursorPosX(ImGui::GetWindowWidth() - rightOffset - textSize.x);
            UI::ShiftCursorY(1.0f + windowPadding.y);

            {
                UI::ScopedFont boldFont(ImGui::GetIO().Fonts->Fonts[0]);
                ImGui::Text(title.c_str());
            }
            UI::SetTooltip("Current project (" + Library::GetActive()->GetConfig().LibraryFileName + ")");

            UI::DrawBorder(UI::RectExpanded(UI::GetItemRect(), 24.0f, 68.0f), 1.0f, 3.0f, 0.0f, -60.0f);
        }

        {
            // Centered Window title
            ImVec2 currentCursorPos = ImGui::GetCursorPos();
            const char* title = "Hazelnut " AL_VERSION;
            ImVec2 textSize = ImGui::CalcTextSize(title);
            ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() * 0.5f - textSize.x * 0.5f,
                                       2.0f + windowPadding.y + 6.0f));
            UI::ScopedFont titleBoldFont(UI::Fonts::Get("BoldTitle"));
            ImGui::Text("%s [%s]", title, Application::GetConfigurationName()); // Draw title
            ImGui::SetCursorPos(currentCursorPos);
        }

        // Current Scene name
        {
            UI::ScopedColor textColour(ImGuiCol_Text, Colors::Theme::text);
            //const std::string sceneName = m_CurrentScene->GetName();
            const std::string sceneName = Utils::RemoveExtension(
                std::filesystem::path(m_SceneFilePath).filename().string());

            ImGui::SetCursorPosX(menuBarRight);
            UI::ShiftCursorX(50.0f);

            {
                UI::ScopedFont boldFont(ImGui::GetIO().Fonts->Fonts[0]);
                ImGui::Text(sceneName.c_str());
            }
            UI::SetTooltip("Current scene (" + m_SceneFilePath + ")");

            constexpr float underlineThickness = 2.0f;
            constexpr float underlineExpandWidth = 4.0f;
            ImRect itemRect = UI::RectExpanded(UI::GetItemRect(), underlineExpandWidth, 0.0f);

            // Horizontal line
            //itemRect.Min.y = itemRect.Max.y - underlineThickness;
            //itemRect = UI::RectOffset(itemRect, 0.0f, underlineThickness * 2.0f);

            // Vertical line
            itemRect.Max.x = itemRect.Min.x + underlineThickness;
            itemRect = UI::RectOffset(itemRect, -underlineThickness * 2.0f, 0.0f);

            drawList->AddRectFilled(itemRect.Min, itemRect.Max, Colors::Theme::muted, 2.0f);
        }
        ImGui::ResumeLayout();

        // Window buttons
        const ImU32 buttonColN = UI::ColorWithMultipliedValue(Colors::Theme::text, 0.9f);
        const ImU32 buttonColH = UI::ColorWithMultipliedValue(Colors::Theme::text, 1.2f);
        constexpr ImU32 buttonColP = Colors::Theme::textDarker;
        constexpr float buttonWidth = 14.0f;
        constexpr float buttonHeight = 14.0f;

        // Minimize Button
        ImGui::Spring();
        UI::ShiftCursorY(8.0f);
        {
            const int iconWidth = EditorResources::MinimizeIcon->GetWidth();
            const int iconHeight = EditorResources::MinimizeIcon->GetHeight();
            const float padY = (buttonHeight - static_cast<float>(iconHeight)) / 2.0f;
            if (ImGui::InvisibleButton("Minimize", ImVec2(buttonWidth, buttonHeight)))
            {
                // TODO: move this stuff to a better place, like Window class
                if (auto* window = static_cast<GLFWwindow*>(Application::Get().GetWindow().GetNativeWindow()))
                {
                    Application::Get().QueueEvent([window]() { glfwIconifyWindow(window); });
                }
            }

            UI::DrawButtonImage(EditorResources::MinimizeIcon, buttonColN, buttonColH, buttonColP,
                                UI::RectExpanded(UI::GetItemRect(), 0.0f, -padY));
        }


        // Maximize Button
        ImGui::Spring(-1.0f, 17.0f);
        UI::ShiftCursorY(8.0f);
        {
            const int iconWidth = EditorResources::MaximizeIcon->GetWidth();
            const int iconHeight = EditorResources::MaximizeIcon->GetHeight();

            auto* window = static_cast<GLFWwindow*>(Application::Get().GetWindow().GetNativeWindow());
            bool isMaximized = static_cast<bool>(glfwGetWindowAttrib(window, GLFW_MAXIMIZED));

            if (ImGui::InvisibleButton("Maximize", ImVec2(buttonWidth, buttonHeight)))
            {
                // TODO: move this stuff to a better place, like Window class
                if (isMaximized)
                {
                    Application::Get().QueueEvent([window]() { glfwRestoreWindow(window); });
                }
                else
                {
                    Application::Get().QueueEvent([]() { Application::Get().GetWindow().Maximize(); });
                }
            }

            UI::DrawButtonImage(isMaximized ? EditorResources::RestoreIcon : EditorResources::MaximizeIcon, buttonColN,
                                buttonColH, buttonColP);
        }


        // Close Button
        ImGui::Spring(-1.0f, 15.0f);
        UI::ShiftCursorY(8.0f);
        {
            const int iconWidth = EditorResources::CloseIcon->GetWidth();
            const int iconHeight = EditorResources::CloseIcon->GetHeight();
            if (ImGui::InvisibleButton("Close", ImVec2(buttonWidth, buttonHeight)))
            {
                Application::Get().DispatchEvent<WindowCloseEvent>();
            }

            UI::DrawButtonImage(EditorResources::CloseIcon, Colors::Theme::text,
                                UI::ColorWithMultipliedValue(Colors::Theme::text, 1.4f), buttonColP);
        }

        ImGui::Spring(-1.0f, 18.0f);
        ImGui::EndHorizontal();

        return titlebarHeight;
    }

    void LibraryLayer::UI_HandleManualWindowResize()
    {
        auto* window = static_cast<GLFWwindow*>(Application::Get().GetWindow().GetNativeWindow());
        const bool maximized = (bool)glfwGetWindowAttrib(window, GLFW_MAXIMIZED);

        ImVec2 newSize, newPosition;
        if (!maximized && UI::UpdateWindowManualResize(ImGui::GetCurrentWindow(), newSize, newPosition))
        {
            // On Windows we hook into the GLFW win32 window internals
#ifndef AL_PLATFORM_WINDOWS
			glfwSetWindowPos(window, newPosition.x, newPosition.y);
			glfwSetWindowSize(window, newSize.x, newSize.y);
#endif
        }
    }

    bool LibraryLayer::UI_TitleBarHitTest(int /*x*/, int /*y*/) const
    {
        return m_TitleBarHovered;
    }

    void LibraryLayer::UI_GizmosToolbar()
    {
        if (!m_ShowGizmosInPlayMode && m_CurrentScene == m_RuntimeScene)
            return;

        UI::PushID();

        UI::ScopedStyle disableSpacing(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
        UI::ScopedStyle disableWindowBorder(ImGuiStyleVar_WindowBorderSize, 0.0f);
        UI::ScopedStyle windowRounding(ImGuiStyleVar_WindowRounding, 4.0f);
        UI::ScopedStyle disablePadding(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

        constexpr float buttonSize = 18.0f;
        constexpr float edgeOffset = 4.0f;
        constexpr float windowHeight = 32.0f; // annoying limitation of ImGui, window can't be smaller than 32 pixels
        constexpr float numberOfButtons = 4.0f;
        constexpr float backgroundWidth = edgeOffset * 6.0f + buttonSize * numberOfButtons + edgeOffset * (
            numberOfButtons - 1.0f) * 2.0f;

        ImGui::SetNextWindowPos(ImVec2(m_ViewportBounds[0].x + 14, m_ViewportBounds[0].y + edgeOffset));
        ImGui::SetNextWindowSize(ImVec2(backgroundWidth, windowHeight));
        ImGui::SetNextWindowBgAlpha(0.0f);
        ImGui::Begin("##viewport_tools", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking);

        // A hack to make icon panel appear smaller than minimum allowed by ImGui size
        // Filling the background for the desired 26px height
        constexpr float desiredHeight = 26.0f;
        ImRect background = UI::RectExpanded(ImGui::GetCurrentWindow()->Rect(), 0.0f,
                                             -(windowHeight - desiredHeight) / 2.0f);
        ImGui::GetWindowDrawList()->AddRectFilled(background.Min, background.Max, IM_COL32(15, 15, 15, 127), 4.0f);

        ImGui::BeginVertical("##gizmosV", {backgroundWidth, ImGui::GetContentRegionAvail().y});
        ImGui::Spring();
        ImGui::BeginHorizontal("##gizmosH", {backgroundWidth, ImGui::GetContentRegionAvail().y});
        ImGui::Spring();
        {
            UI::ScopedStyle enableSpacing(ImGuiStyleVar_ItemSpacing, ImVec2(edgeOffset * 2.0f, 0));

            const ImColor c_SelectedGizmoButtonColor = Colors::Theme::accent;
            const ImColor c_UnselectedGizmoButtonColor = Colors::Theme::textBrighter;

            auto gizmoButton = [&c_SelectedGizmoButtonColor, buttonSize](
                const Ref<Texture2D>& icon, const ImColor& tint, float paddingY = 0.0f)
            {
                const float height = std::min(static_cast<float>(icon->GetHeight()), buttonSize) - paddingY * 2.0f;
                const float width = static_cast<float>(icon->GetWidth()) / static_cast<float>(icon->GetHeight()) *
                    height;
                const bool clicked = ImGui::InvisibleButton(UI::GenerateID(), ImVec2(width, height));
                UI::DrawButtonImage(icon,
                                    tint,
                                    tint,
                                    tint,
                                    UI::RectOffset(UI::GetItemRect(), 0.0f, paddingY));

                return clicked;
            };

            ImColor buttonTint = m_GizmoType == -1 ? c_SelectedGizmoButtonColor : c_UnselectedGizmoButtonColor;
            if (gizmoButton(EditorResources::PointerIcon, buttonTint))
                m_GizmoType = -1;
            UI::SetTooltip("Select");

            buttonTint = m_GizmoType == ImGuizmo::OPERATION::TRANSLATE
                             ? c_SelectedGizmoButtonColor
                             : c_UnselectedGizmoButtonColor;
            if (gizmoButton(EditorResources::MoveIcon, buttonTint))
                m_GizmoType = ImGuizmo::OPERATION::TRANSLATE;
            UI::SetTooltip("Translate");

            buttonTint = m_GizmoType == ImGuizmo::OPERATION::ROTATE
                             ? c_SelectedGizmoButtonColor
                             : c_UnselectedGizmoButtonColor;
            if (gizmoButton(EditorResources::RotateIcon, buttonTint))
                m_GizmoType = ImGuizmo::OPERATION::ROTATE;
            UI::SetTooltip("Rotate");

            buttonTint = m_GizmoType == ImGuizmo::OPERATION::SCALE
                             ? c_SelectedGizmoButtonColor
                             : c_UnselectedGizmoButtonColor;
            if (gizmoButton(EditorResources::ScaleIcon, buttonTint))
                m_GizmoType = ImGuizmo::OPERATION::SCALE;
            UI::SetTooltip("Scale");
        }
        ImGui::Spring();
        ImGui::EndHorizontal();
        ImGui::Spring();
        ImGui::EndVertical();

        ImGui::End();

        UI::PopID();
    }

    void LibraryLayer::UI_CentralToolbar()
    {
        UI::PushID();

        UI::ScopedStyle disableSpacing(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
        UI::ScopedStyle disableWindowBorder(ImGuiStyleVar_WindowBorderSize, 0.0f);
        UI::ScopedStyle windowRounding(ImGuiStyleVar_WindowRounding, 4.0f);
        UI::ScopedStyle disablePadding(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

        constexpr float buttonSize = 18.0f + 5.0f;
        constexpr float edgeOffset = 4.0f;
        constexpr float windowHeight = 32.0f; // annoying limitation of ImGui, window can't be smaller than 32 pixels
        constexpr float numberOfButtons = 3.0f;
        constexpr float backgroundWidth = edgeOffset * 6.0f + buttonSize * numberOfButtons + edgeOffset * (
            numberOfButtons -
            1.0f) * 2.0f;

        float toolbarX = (m_ViewportBounds[0].x + m_ViewportBounds[1].x) / 2.0f;
        ImGui::SetNextWindowPos(ImVec2(toolbarX - (backgroundWidth / 2.0f), m_ViewportBounds[0].y + edgeOffset));
        ImGui::SetNextWindowSize(ImVec2(backgroundWidth, windowHeight));
        ImGui::SetNextWindowBgAlpha(0.0f);
        ImGui::Begin("##viewport_central_toolbar", 0, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking);

        // A hack to make icon panel appear smaller than minimum allowed by ImGui size
        // Filling the background for the desired 26px height
        constexpr float desiredHeight = 26.0f + 5.0f;
        ImRect background = UI::RectExpanded(ImGui::GetCurrentWindow()->Rect(), 0.0f,
                                             -(windowHeight - desiredHeight) / 2.0f);
        ImGui::GetWindowDrawList()->AddRectFilled(background.Min, background.Max, IM_COL32(15, 15, 15, 127), 4.0f);

        ImGui::BeginVertical("##viewport_central_toolbarV", {backgroundWidth, ImGui::GetContentRegionAvail().y});
        ImGui::Spring();
        ImGui::BeginHorizontal("##viewport_central_toolbarH", {backgroundWidth, ImGui::GetContentRegionAvail().y});
        ImGui::Spring();
        {
            UI::ScopedStyle enableSpacing(ImGuiStyleVar_ItemSpacing, ImVec2(edgeOffset * 2.0f, 0));

            const ImColor c_ButtonTint = Colors::Theme::text;
            const ImColor c_SimulateButtonTint = m_SceneState == SceneState::Simulate
                                                     ? ImColor(1.0f, 0.75f, 0.75f, 1.0f)
                                                     : c_ButtonTint;

            auto toolbarButton = [buttonSize](const Ref<Texture2D>& icon, const ImColor& tint, float paddingY = 0.0f)
            {
                const float height = std::min(static_cast<float>(icon->GetHeight()), buttonSize) - paddingY * 2.0f;
                const float width = static_cast<float>(icon->GetWidth()) / static_cast<float>(icon->GetHeight()) *
                    height;
                const bool clicked = ImGui::InvisibleButton(UI::GenerateID(), ImVec2(width, height));
                UI::DrawButtonImage(icon,
                                    tint,
                                    tint,
                                    tint,
                                    UI::RectOffset(UI::GetItemRect(), 0.0f, paddingY));

                return clicked;
            };

            Ref<Texture2D> buttonTex = m_SceneState == SceneState::Play
                                           ? EditorResources::StopIcon
                                           : EditorResources::PlayIcon;
            if (toolbarButton(buttonTex, c_ButtonTint))
            {
                m_TitleBarPreviousColor = m_TitleBarActiveColor;
                if (m_SceneState == SceneState::Edit)
                {
                    m_TitleBarTargetColor = Colors::Theme::titlebarOrange;
                    OnScenePlay();
                }
                else if (m_SceneState != SceneState::Simulate)
                {
                    m_TitleBarTargetColor = Colors::Theme::titlebarGreen;
                    OnSceneStop();
                }

                m_AnimateTitleBarColor = true;
            }
            UI::SetTooltip(m_SceneState == SceneState::Edit ? "Play" : "Stop");

            if (toolbarButton(EditorResources::SimulateIcon, c_SimulateButtonTint))
            {
                if (m_SceneState == SceneState::Edit)
                    OnSceneStartSimulation();
                else if (m_SceneState == SceneState::Simulate)
                    OnSceneStopSimulation();
            }
            UI::SetTooltip(m_SceneState == SceneState::Simulate ? "Stop" : "Simulate Physics");

            if (toolbarButton(EditorResources::PauseIcon, c_ButtonTint))
            {
                if (m_SceneState == SceneState::Play)
                    m_SceneState = SceneState::Pause;
                else if (m_SceneState == SceneState::Pause)
                    m_SceneState = SceneState::Play;
            }
            UI::SetTooltip(m_SceneState == SceneState::Pause ? "Resume" : "Pause");
        }
        ImGui::Spring();
        ImGui::EndHorizontal();
        ImGui::Spring();
        ImGui::EndVertical();

        ImGui::End();

        UI::PopID();
    }

    void LibraryLayer::UI_ViewportSettings()
    {
        UI::PushID();

        UI::ScopedStyle disableSpacing(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
        UI::ScopedStyle disableWindowBorder(ImGuiStyleVar_WindowBorderSize, 0.0f);
        UI::ScopedStyle windowRounding(ImGuiStyleVar_WindowRounding, 4.0f);
        UI::ScopedStyle disablePadding(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

        constexpr float buttonSize = 18.0f;
        constexpr float edgeOffset = 2.0f;
        constexpr float windowHeight = 32.0f; // annoying limitation of ImGui, window can't be smaller than 32 pixels
        constexpr float numberOfButtons = 1.0f;
        constexpr float backgroundWidth = edgeOffset * 6.0f + buttonSize * numberOfButtons + edgeOffset * (
            numberOfButtons -
            1.0f) * 2.0f;

        ImGui::SetNextWindowPos(
            ImVec2(m_ViewportBounds[1].x - backgroundWidth - 14, m_ViewportBounds[0].y + edgeOffset));
        ImGui::SetNextWindowSize(ImVec2(backgroundWidth, windowHeight));
        ImGui::SetNextWindowBgAlpha(0.0f);
        ImGui::Begin("##viewport_settings", 0, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking);

        // A hack to make icon panel appear smaller than minimum allowed by ImGui size
        // Filling the background for the desired 26px height
        constexpr float desiredHeight = 26.0f;
        ImRect background = UI::RectExpanded(ImGui::GetCurrentWindow()->Rect(), 0.0f,
                                             -(windowHeight - desiredHeight) / 2.0f);
        ImGui::GetWindowDrawList()->AddRectFilled(background.Min, background.Max, IM_COL32(15, 15, 15, 127), 4.0f);

        bool openSettingsPopup = false;

        ImGui::BeginVertical("##viewportSettingsV", {backgroundWidth, ImGui::GetContentRegionAvail().y});
        ImGui::Spring();
        ImGui::BeginHorizontal("##viewportSettingsH", {backgroundWidth, ImGui::GetContentRegionAvail().y});
        ImGui::Spring();
        {
            UI::ScopedStyle enableSpacing(ImGuiStyleVar_ItemSpacing, ImVec2(edgeOffset * 2.0f, 0));

            const ImColor c_SelectedGizmoButtonColor = Colors::Theme::accent;
            const ImColor c_UnselectedGizmoButtonColor = Colors::Theme::textBrighter;

            auto imageButton = [&c_SelectedGizmoButtonColor, buttonSize](
                const Ref<Texture2D>& icon, const ImColor& tint, float paddingY = 0.0f)
            {
                const float height = std::min(static_cast<float>(icon->GetHeight()), buttonSize) - paddingY * 2.0f;
                const float width = static_cast<float>(icon->GetWidth()) / static_cast<float>(icon->GetHeight()) *
                    height;
                const bool clicked = ImGui::InvisibleButton(UI::GenerateID(), ImVec2(width, height));
                UI::DrawButtonImage(icon,
                                    tint,
                                    tint,
                                    tint,
                                    UI::RectOffset(UI::GetItemRect(), 0.0f, paddingY));

                return clicked;
            };

            if (imageButton(EditorResources::GearIcon, c_UnselectedGizmoButtonColor))
                openSettingsPopup = true;
            UI::SetTooltip("Viewport Settings");
        }
        ImGui::Spring();
        ImGui::EndHorizontal();
        ImGui::Spring();
        ImGui::EndVertical();

        // Draw the settings popup
        {
            int32_t sectionIdx = 0;

            static float popupWidth = 310.0f;

            auto beginSection = [&sectionIdx](const char* name)
            {
                if (sectionIdx > 0)
                    UI::ShiftCursorY(5.5f);

                UI::Fonts::PushFont("Bold");
                ImGui::TextUnformatted(name);
                UI::Fonts::PopFont();
                UI::Draw::Underline(Colors::Theme::backgroundDark);
                UI::ShiftCursorY(3.5f);

                bool result = ImGui::BeginTable("##section_table", 2, ImGuiTableFlags_SizingStretchSame);
                if (result)
                {
                    ImGui::TableSetupColumn("Labels", ImGuiTableColumnFlags_WidthFixed, popupWidth * 0.5f);
                    ImGui::TableSetupColumn("Widgets", ImGuiTableColumnFlags_WidthFixed, popupWidth * 0.5f);
                }

                sectionIdx++;
                return result;
            };

            auto endSection = []()
            {
                ImGui::EndTable();
            };

            auto slider = [](const char* label, float& value, float min = 0.0f, float max = 0.0f)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextUnformatted(label);
                ImGui::TableSetColumnIndex(1);
                ImGui::SetNextItemWidth(-1);
                UI::ShiftCursor(GImGui->Style.FramePadding.x, -GImGui->Style.FramePadding.y);
                return UI::SliderFloat(UI::GenerateID(), &value, min, max);
            };

            auto drag = [](const char* label, float& value, float delta = 1.0f, float min = 0.0f, float max = 0.0f)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextUnformatted(label);
                ImGui::TableSetColumnIndex(1);
                ImGui::SetNextItemWidth(-1);
                UI::ShiftCursor(GImGui->Style.FramePadding.x, -GImGui->Style.FramePadding.y);
                return UI::DragFloat(UI::GenerateID(), &value, delta, min, max);
            };

            auto checkbox = [](const char* label, bool& value)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextUnformatted(label);
                ImGui::TableSetColumnIndex(1);
                auto table = ImGui::GetCurrentTable();
                float columnWidth = ImGui::TableGetMaxColumnWidth(table, 1);
                UI::ShiftCursor(columnWidth - ImGui::GetFrameHeight() - ImGui::GetStyle().ItemInnerSpacing.x,
                                -GImGui->Style.FramePadding.y);
                return UI::Checkbox(UI::GenerateID(), &value);
            };

            auto dropdown = [](const char* label, const char** options, int32_t optionCount, int32_t* selected)
            {
                const char* current = options[*selected];
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextUnformatted(label);
                ImGui::TableSetColumnIndex(1);
                ImGui::PushItemWidth(-1);

                bool result = false;
                UI::ShiftCursor(GImGui->Style.FramePadding.x, -GImGui->Style.FramePadding.y);
                if (UI::BeginCombo(UI::GenerateID(), current))
                {
                    for (int i = 0; i < optionCount; i++)
                    {
                        const bool is_selected = (current == options[i]);
                        if (ImGui::Selectable(options[i], is_selected))
                        {
                            current = options[i];
                            *selected = i;
                            result = true;
                        }

                        if (is_selected)
                            ImGui::SetItemDefaultFocus();
                    }
                    UI::EndCombo();
                }
                ImGui::PopItemWidth();

                return result;
            };

            UI::ScopedStyle itemSpacing(ImGuiStyleVar_ItemSpacing, ImVec2(0, 5.5f));
            UI::ScopedStyle windowPadding(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));
            UI::ScopedStyle windowRounding(ImGuiStyleVar_PopupRounding, 4.0f);
            UI::ScopedStyle cellPadding(ImGuiStyleVar_CellPadding, ImVec2(0.0f, 5.5f));

            if (openSettingsPopup)
                ImGui::OpenPopup("ViewportSettingsPanel");

            ImGui::SetNextWindowPos({
                (m_ViewportBounds[1].x - popupWidth) - 34, m_ViewportBounds[0].y + edgeOffset + windowHeight
            });
            if (ImGui::BeginPopup("ViewportSettingsPanel", ImGuiWindowFlags_NoMove))
            {
                // NOTE(Peter): This method is currently only called for the main viewport because the second viewport is currently a bit broken
                //				We may want to render these settings for both viewports at some point, and tbh that would be really easy to do
                auto& viewportRenderOptions = m_ViewportRenderer->GetOptions();

                if (beginSection("General"))
                {
                    static const char* selectionModes[] = {"Entity", "Submesh"};
                    dropdown("Selection Mode", selectionModes, 2, reinterpret_cast<int32_t*>(&m_SelectionMode));

                    static const char* s_TransformTargetNames[] = {"Median Point", "Individual Origins"};
                    dropdown("Multi-Transform Target", s_TransformTargetNames, 2,
                             reinterpret_cast<int32_t*>(&m_MultiTransformTarget));

                    endSection();
                }

                if (beginSection("Display"))
                {
                    checkbox("Show Icons", m_ShowIcons);
                    checkbox("Show Gizmos", m_ShowGizmos);
                    checkbox("Show Gizmos In Play Mode", m_ShowGizmosInPlayMode);
                    checkbox("Show Bounding Boxes", m_ShowBoundingBoxes);
                    if (m_ShowBoundingBoxes)
                    {
                        checkbox("Selected Entity", m_ShowBoundingBoxSelectedMeshOnly);

                        if (m_ShowBoundingBoxSelectedMeshOnly)
                            checkbox("Submeshes", m_ShowBoundingBoxSubmeshes);
                    }

                    checkbox("Show Grid", viewportRenderOptions.ShowGrid);
                    checkbox("Show Selected Wireframe", viewportRenderOptions.ShowSelectedInWireframe);

                    checkbox("Show Animation Debug", viewportRenderOptions.ShowAnimationDebug);

                    static const char* physicsColliderViewOptions[] = {"Selected Entity", "All"};
                    checkbox("Show Physics Colliders", viewportRenderOptions.ShowPhysicsColliders);
                    dropdown("Physics Collider Mode", physicsColliderViewOptions, 2,
                             reinterpret_cast<int32_t*>(&viewportRenderOptions.PhysicsColliderMode));
                    checkbox("Show Colliders On Top", viewportRenderOptions.ShowPhysicsCollidersOnTop);

                    if (drag("Line Width", m_LineWidth, 0.5f, 1.0f, 10.0f))
                    {
                        m_Renderer2D->SetLineWidth(m_LineWidth);
                        m_ViewportRenderer->SetLineWidth(m_LineWidth);
                    }

                    endSection();
                }

                if (beginSection("Scene Camera"))
                {
                    slider("Exposure", m_EditorCamera.GetExposure(), 0.0f, 5.0f);
                    drag("Speed", m_EditorCamera.m_NormalSpeed, 0.001f, 0.0002f, 0.5f);

                    endSection();
                }

                ImGui::EndPopup();
            }
        }

        ImGui::End();

        UI::PopID();
    }

    void LibraryLayer::UI_DrawGizmos()
    {
        AL_PROFILE_FUNC();

        if (m_SelectionMode != SelectionMode::Entity || m_GizmoType == -1)
            return;

        const auto& selections = SelectionManager::GetSelections(SelectionContext::Scene);

        if (selections.empty())
            return;

        ImGuizmo::SetOrthographic(false);
        ImGuizmo::SetDrawlist();
        ImGuizmo::SetRect(ImGui::GetWindowPos().x, ImGui::GetWindowPos().y, ImGui::GetWindowWidth(),
                          ImGui::GetWindowHeight());

        bool snap = Input::IsKeyDown(AL_KEY_LEFT_CONTROL);

        float snapValue = GetSnapValue();
        float snapValues[3] = {snapValue, snapValue, snapValue};

        glm::mat4 projectionMatrix, viewMatrix;
        if (m_SceneState == SceneState::Play && !m_EditorCameraInRuntime)
        {
            Entity cameraEntity = m_CurrentScene->GetMainCameraEntity();
            SceneCamera& camera = cameraEntity.GetComponent<CameraComponent>();
            projectionMatrix = camera.GetProjectionMatrix();
            viewMatrix = glm::inverse(m_CurrentScene->GetWorldSpaceTransformMatrix(cameraEntity));
        }
        else
        {
            projectionMatrix = m_EditorCamera.GetProjectionMatrix();
            viewMatrix = m_EditorCamera.GetViewMatrix();
        }

        if (selections.size() == 1)
        {
            Entity entity = m_CurrentScene->GetEntityWithUUID(selections[0]);
            TransformComponent& entityTransform = entity.Transform();
            glm::mat4 transform = m_CurrentScene->GetWorldSpaceTransformMatrix(entity);

            if (ImGuizmo::Manipulate(
                    glm::value_ptr(viewMatrix),
                    glm::value_ptr(projectionMatrix),
                    static_cast<ImGuizmo::OPERATION>(m_GizmoType),
                    ImGuizmo::LOCAL,
                    glm::value_ptr(transform),
                    nullptr,
                    snap ? snapValues : nullptr)
            )
            {
                if (Entity parent = m_CurrentScene->TryGetEntityWithUUID(entity.GetParentUUID()))
                {
                    glm::mat4 parentTransform = m_CurrentScene->GetWorldSpaceTransformMatrix(parent);
                    transform = glm::inverse(parentTransform) * transform;
                }

                // Manipulated transform is now in local space of parent (= world space if no parent)
                // We can decompose into translation, rotation, and scale and compare with original
                // to figure out how to best update entity transform
                //
                // Why do we do this instead of just setting the entire entity transform?
                // Because it's more robust to set only those components of transform
                // that we are meant to be changing (dictated by m_GizmoType).  That way we avoid
                // small drift (particularly in rotation and scale) due numerical precision issues
                // from all those matrix operations.
                glm::vec3 translation;
                glm::quat rotation;
                glm::vec3 scale;
                Math::DecomposeTransform(transform, translation, rotation, scale);

                switch (m_GizmoType)
                {
                case ImGuizmo::TRANSLATE:
                    {
                        entityTransform.Translation = translation;
                        break;
                    }
                case ImGuizmo::ROTATE:
                    {
                        // Do this in Euler in an attempt to preserve any full revolutions (> 360)
                        glm::vec3 originalRotationEuler = entityTransform.GetRotationEuler();

                        // Map original rotation to range [-180, 180] which is what ImGuizmo gives us
                        originalRotationEuler.x = fmodf(originalRotationEuler.x + glm::pi<float>(),
                                                        glm::two_pi<float>()) - glm::pi<float>();
                        originalRotationEuler.y = fmodf(originalRotationEuler.y + glm::pi<float>(),
                                                        glm::two_pi<float>()) - glm::pi<float>();
                        originalRotationEuler.z = fmodf(originalRotationEuler.z + glm::pi<float>(),
                                                        glm::two_pi<float>()) - glm::pi<float>();

                        glm::vec3 deltaRotationEuler = glm::eulerAngles(rotation) - originalRotationEuler;

                        // Try to avoid drift due numeric precision
                        if (fabs(deltaRotationEuler.x) < 0.001) deltaRotationEuler.x = 0.0f;
                        if (fabs(deltaRotationEuler.y) < 0.001) deltaRotationEuler.y = 0.0f;
                        if (fabs(deltaRotationEuler.z) < 0.001) deltaRotationEuler.z = 0.0f;

                        entityTransform.SetRotationEuler(entityTransform.GetRotationEuler() += deltaRotationEuler);
                        break;
                    }
                case ImGuizmo::SCALE:
                    {
                        entityTransform.Scale = scale;
                        break;
                    }
                }
            }
        }
        else
        {
            if (m_MultiTransformTarget == TransformationTarget::MedianPoint && m_GizmoType == ImGuizmo::SCALE)
            {
                // NOTE(Peter): Disabling multi-entity scaling for median point mode for now since it causes strange scaling behavior
                return;
            }

            glm::vec3 medianLocation = glm::vec3(0.0f);
            glm::vec3 medianScale = glm::vec3(1.0f);
            glm::vec3 medianRotation = glm::vec3(0.0f);
            for (auto entityID : selections)
            {
                Entity entity = m_CurrentScene->GetEntityWithUUID(entityID);
                medianLocation += entity.Transform().Translation;
                medianScale += entity.Transform().Scale;
                medianRotation += entity.Transform().GetRotationEuler();
            }
            medianLocation /= selections.size();
            medianScale /= selections.size();
            medianRotation /= selections.size();

            glm::mat4 medianPointMatrix = glm::translate(glm::mat4(1.0f), medianLocation)
                * glm::toMat4(glm::quat(medianRotation))
                * glm::scale(glm::mat4(1.0f), medianScale);

            glm::mat4 deltaMatrix = glm::mat4(1.0f);

            if (ImGuizmo::Manipulate(
                    glm::value_ptr(viewMatrix),
                    glm::value_ptr(projectionMatrix),
                    static_cast<ImGuizmo::OPERATION>(m_GizmoType),
                    ImGuizmo::LOCAL,
                    glm::value_ptr(medianPointMatrix),
                    glm::value_ptr(deltaMatrix),
                    snap ? snapValues : nullptr)
            )
            {
                switch (m_MultiTransformTarget)
                {
                case TransformationTarget::MedianPoint:
                    {
                        for (auto entityID : selections)
                        {
                            Entity entity = m_CurrentScene->GetEntityWithUUID(entityID);
                            TransformComponent& transform = entity.Transform();
                            transform.SetTransform(deltaMatrix * transform.GetTransform());
                        }

                        break;
                    }
                case TransformationTarget::IndividualOrigins:
                    {
                        glm::vec3 deltaTranslation, deltaScale;
                        glm::quat deltaRotation;
                        Math::DecomposeTransform(deltaMatrix, deltaTranslation, deltaRotation, deltaScale);

                        for (auto entityID : selections)
                        {
                            Entity entity = m_CurrentScene->GetEntityWithUUID(entityID);
                            TransformComponent& transform = entity.Transform();

                            switch (m_GizmoType)
                            {
                            case ImGuizmo::TRANSLATE:
                                {
                                    transform.Translation += deltaTranslation;
                                    break;
                                }
                            case ImGuizmo::ROTATE:
                                {
                                    transform.SetRotationEuler(
                                        transform.GetRotationEuler() + glm::eulerAngles(deltaRotation));
                                    break;
                                }
                            case ImGuizmo::SCALE:
                                {
                                    if (deltaScale != glm::vec3(1.0f, 1.0f, 1.0f))
                                        transform.Scale *= deltaScale;
                                    break;
                                }
                            }
                        }
                        break;
                    }
                }
            }
        }
    }

    void LibraryLayer::UI_HandleAssetDrop()
    {
        if (!ImGui::BeginDragDropTarget())
            return;

        if (auto data = ImGui::AcceptDragDropPayload("asset_payload"))
        {
            uint64_t count = data->DataSize / sizeof(AssetHandle);

            for (uint64_t i = 0; i < count; i++)
            {
                AssetHandle assetHandle = *(static_cast<AssetHandle*>(data->Data) + i);
                const AssetMetadata& assetData = Library::GetEditorAssetManager()->GetMetadata(assetHandle);

                // We can't really support dragging and dropping scenes when we're dropping multiple assets
                if (count == 1 && assetData.Type == AssetType::Scene)
                {
                    OpenScene(assetData);
                    break;
                }

                if (Ref<Asset> asset = AssetManager::GetAsset<Asset>(assetHandle))
                {
                    if (asset->GetAssetType() == AssetType::MeshSource)
                    {
                        OnCreateMeshFromMeshSource({}, asset.As<MeshSource>());
                    }
                    else if (asset->GetAssetType() == AssetType::Mesh)
                    {
                        auto mesh = asset.As<Mesh>();
                        auto rootEntity = m_EditorScene->InstantiateMesh(mesh);
                        SelectionManager::DeselectAll();
                        SelectionManager::Select(SelectionContext::Scene, rootEntity.GetUUID());
                    }
                    else if (asset->GetAssetType() == AssetType::StaticMesh)
                    {
                        auto staticMesh = asset.As<StaticMesh>();
                        auto rootEntity = m_EditorScene->InstantiateStaticMesh(staticMesh);
                        SelectionManager::DeselectAll();
                        SelectionManager::Select(SelectionContext::Scene, rootEntity.GetUUID());
                    }
                }
                else
                {
                    m_InvalidAssetMetadataPopupData.Metadata = assetData;
                    UI_ShowInvalidAssetMetadataPopup();
                }
            }
        }

        ImGui::EndDragDropTarget();
    }

    void LibraryLayer::UI_ShowNewLibraryPopup()
    {
        UI::ShowMessageBox("New Library", [this]()
        {
            UI::ScopedStyle padding(ImGuiStyleVar_FramePadding, ImVec2(10, 7));

            UI::Fonts::PushFont("Bold");
            const std::string fullLibraryPath = strlen(s_NewLibraryFilePathBuffer) > 0
                                                    ? std::string(s_NewLibraryFilePathBuffer) + "/" + std::string(
                                                        s_LibraryNameBuffer)
                                                    : "";
            ImGui::Text("Full Library Path: %s", fullLibraryPath.c_str());
            UI::Fonts::PopFont();

            ImGui::SetNextItemWidth(-1);
            ImGui::InputTextWithHint("##new_library_name", "Library Name", s_LibraryNameBuffer,
                                     MAX_LIBRARY_NAME_LENGTH);

            const ImVec2 label_size = ImGui::CalcTextSize("...", nullptr, true);
            const auto& style = ImGui::GetStyle();
            const ImVec2 button_size = ImGui::CalcItemSize(ImVec2(0, 0), label_size.x + style.FramePadding.x * 2.0f,
                                                           label_size.y + style.FramePadding.y * 2.0f);

            ImGui::SetNextItemWidth(590 - button_size.x - style.FramePadding.x * 2.0f - style.ItemInnerSpacing.x - 1);
            ImGui::InputTextWithHint("##new_librarylocation", "Library Location", s_NewLibraryFilePathBuffer,
                                     MAX_LIBRARY_FILEPATH_LENGTH);

            ImGui::SameLine();

            if (ImGui::Button("..."))
            {
                const std::string result = FileSystem::OpenFolderDialog().string();
                memcpy(s_NewLibraryFilePathBuffer, result.data(), result.length());
            }

            ImGui::Separator();

            UI::Fonts::PushFont("Bold");
            if (ImGui::Button("Create"))
            {
                CreateLibrary(fullLibraryPath);
                ImGui::CloseCurrentPopup();
            }

            ImGui::SameLine();

            if (ImGui::Button("Cancel"))
            {
                memset(s_NewLibraryFilePathBuffer, 0, MAX_LIBRARY_FILEPATH_LENGTH);
                ImGui::CloseCurrentPopup();
            }
            UI::Fonts::PopFont();
        }, 600);
    }

    void LibraryLayer::UI_ShowLoadAutoSavePopup()
    {
        UI::ShowMessageBox("LoadAutoSave", [this]()
        {
            ImGui::Text("The scene has a newer auto-save file.");
            ImGui::Text("Do you want to load the auto-saved scene instead?");

            if (ImGui::Button("Yes"))
            {
                OpenScene(m_LoadAutoSavePopupData.FilePathAuto, false);
                ImGui::CloseCurrentPopup();
            }

            ImGui::SameLine();
            if (ImGui::Button("No"))
            {
                OpenScene(m_LoadAutoSavePopupData.FilePath, false);
                ImGui::CloseCurrentPopup();
            }
        }, 400);
    }

    float LibraryLayer::GetSnapValue()
    {
        const auto& editorSettings = EditorApplicationSettings::Get();

        switch (m_GizmoType)
        {
        case ImGuizmo::OPERATION::TRANSLATE: return editorSettings.TranslationSnapValue;
        case ImGuizmo::OPERATION::ROTATE: return editorSettings.RotationSnapValue;
        case ImGuizmo::OPERATION::SCALE: return editorSettings.ScaleSnapValue;
        }
        return 0.0f;
    }

    void LibraryLayer::DeleteEntity(const Entity& entity)
    {
        if (!entity) return;
        m_EditorScene->DestroyEntity(entity);
    }

    void LibraryLayer::UpdateSceneRendererSettings()
    {
        const std::array renderers = {m_ViewportRenderer, m_SecondViewportRenderer};

        for (Ref<SceneRenderer> renderer : renderers)
        {
            /*SceneRendererOptions& options = renderer->GetOptions();
            options.ShowSelectedInWireframe = m_ShowSelectedWireframe;

            SceneRendererOptions::PhysicsColliderView colliderView = SceneRendererOptions::PhysicsColliderView::None;
            if (m_ShowPhysicsCollidersWireframe)
                colliderView = m_ShowPhysicsCollidersWireframeOnTop ? SceneRendererOptions::PhysicsColliderView::OnTop : SceneRendererOptions::PhysicsColliderView::Normal;
            options.ShowPhysicsColliders = colliderView;*/
        }
    }

    void LibraryLayer::OnUpdate(Timestep ts)
    {
        AL_PROFILE_FUNC();

        AssetManager::SyncWithAssetThread();

        switch (m_SceneState)
        {
        case SceneState::Edit:
            {
                m_EditorCamera.SetActive(m_AllowViewportCameraEvents);
                m_EditorCamera.OnUpdate(ts);
                m_EditorScene->OnUpdateEditor(ts);
                m_EditorScene->OnRenderEditor(m_ViewportRenderer, ts, m_EditorCamera);

                if (m_ShowSecondViewport)
                {
                    m_SecondEditorCamera.SetActive(m_ViewportPanel2Focused);
                    m_SecondEditorCamera.OnUpdate(ts);
                    m_EditorScene->OnRenderEditor(m_SecondViewportRenderer, ts, m_SecondEditorCamera);
                }

                OnRender2D();

                if (const auto& project = Library::GetActive(); project && project->GetConfig().EnableAutoSave)
                {
                    m_TimeSinceLastSave += ts;
                    if (m_TimeSinceLastSave > project->GetConfig().AutoSaveIntervalSeconds)
                    {
                        SaveSceneAuto();
                    }
                }

                break;
            }
        case SceneState::Play:
            {
                m_RuntimeScene->OnUpdateRuntime(ts);

                if (m_EditorCameraInRuntime)
                {
                    m_EditorCamera.SetActive(m_ViewportPanelMouseOver || m_AllowViewportCameraEvents);
                    m_EditorCamera.OnUpdate(ts);
                    m_RuntimeScene->OnRenderEditor(m_ViewportRenderer, ts, m_EditorCamera);
                    OnRender2D();
                }
                else
                {
                    m_RuntimeScene->OnRenderRuntime(m_ViewportRenderer, ts);
                }

                auto sceneUpdateQueue = m_PostSceneUpdateQueue;
                m_PostSceneUpdateQueue.clear();
                for (auto& fn : sceneUpdateQueue)
                    fn();
                break;
            }
        case SceneState::Simulate:
            {
                m_EditorCamera.SetActive(m_AllowViewportCameraEvents);
                m_EditorCamera.OnUpdate(ts);
                m_SimulationScene->OnUpdateRuntime(ts);
                m_SimulationScene->OnRenderSimulation(m_ViewportRenderer, ts, m_EditorCamera);
                break;
            }
        case SceneState::Pause:
            {
                m_EditorCamera.SetActive(m_ViewportPanelMouseOver);
                m_EditorCamera.OnUpdate(ts);

                m_RuntimeScene->OnRenderRuntime(m_ViewportRenderer, ts);
                break;
            }
        }

        if (((Input::IsKeyDown(Almond::KeyCode::LeftAlt) && (Input::IsMouseButtonDown(MouseButton::Left) || (
                Input::IsMouseButtonDown(MouseButton::Middle)))) || Input::IsMouseButtonDown(MouseButton::Right)) && !
            m_StartedCameraClickInViewport && m_ViewportPanelFocused && m_ViewportPanelMouseOver)
            m_StartedCameraClickInViewport = true;

        if (!Input::IsMouseButtonDown(MouseButton::Right) && !(Input::IsKeyDown(Almond::KeyCode::LeftAlt) && (
            Input::IsMouseButtonDown(MouseButton::Left) || (Input::IsMouseButtonDown(MouseButton::Middle)))))
            m_StartedCameraClickInViewport = false;

        AssetEditorPanel::OnUpdate(ts);

        SceneRenderer::WaitForThreads();

        // if (!m_TreeContentBrowserPanel.GetSelectedFilePath().empty())
        // {
        // 	if (m_ViewingFilePath != m_TreeContentBrowserPanel.GetSelectedFilePath())
        // 	{
        // 		m_ViewingFilePath = m_TreeContentBrowserPanel.GetSelectedFilePath();
        // 		m_ViewingImage = Texture2D::Create(m_ViewingFilePath.string());
        // 	}
        //
        // 	Renderer2D::BeginScene(m_EditorCamera);
        // 	const float aspectRatio = float(m_ViewingImage->GetWidth()) / float(m_ViewingImage->GetHeight());
        // 	const glm::mat4 scale = glm::scale(glm::mat4(1.0f), { m_ViewingImage->GetWidth() / 500.0f, m_ViewingImage->GetHeight() / 500.0f, 1.0f});
        // 	Renderer2D::DrawQuad(scale, m_ViewingImage);
        // 	Renderer2D::EndScene();
        // }
    }

    void LibraryLayer::OnEntityDeleted(const Entity& e)
    {
        SelectionManager::Deselect(SelectionContext::Scene, e.GetUUID());
    }

    void LibraryLayer::OnRender2D()
    {
        if (!m_ViewportRenderer->GetFinalPassImage())
            return;

        m_Renderer2D->BeginScene(m_EditorCamera.GetViewProjection(), m_EditorCamera.GetViewMatrix());
        m_Renderer2D->SetTargetFramebuffer(m_ViewportRenderer->GetExternalCompositeFramebuffer());

        if (m_DrawOnTopBoundingBoxes && m_ShowBoundingBoxes)
        {
            if (m_ShowBoundingBoxSelectedMeshOnly)
            {
                const auto& selectedEntities = SelectionManager::GetSelections(SelectionContext::Scene);
                for (const auto& entityID : selectedEntities)
                {
                    Entity entity = m_CurrentScene->GetEntityWithUUID(entityID);

                    if (const auto mc = entity.TryGetComponent<SubmeshComponent>(); mc)
                    {
                        if (auto mesh = AssetManager::GetAsset<Mesh>(mc->Mesh); mesh)
                        {
                            if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
                            {
                                if (m_ShowBoundingBoxSubmeshes)
                                {
                                    const auto& submeshIndices = mesh->GetSubmeshes();
                                    const auto& submeshes = meshSource->GetSubmeshes();

                                    for (uint32_t submeshIndex : submeshIndices)
                                    {
                                        glm::mat4 transform = m_CurrentScene->GetWorldSpaceTransformMatrix(entity);
                                        const AABB& aabb = submeshes[submeshIndex].BoundingBox;
                                        m_Renderer2D->DrawAABB(aabb, transform * submeshes[submeshIndex].Transform,
                                                               glm::vec4{1.0f, 1.0f, 1.0f, 1.0f});
                                    }
                                }
                                else
                                {
                                    glm::mat4 transform = m_CurrentScene->GetWorldSpaceTransformMatrix(entity);
                                    const AABB& aabb = meshSource->GetBoundingBox();
                                    m_Renderer2D->DrawAABB(aabb, transform, glm::vec4{1.0f, 1.0f, 1.0f, 1.0f});
                                }
                            }
                        }
                    }
                    else if (entity.HasComponent<StaticMeshComponent>())
                    {
                        if (auto mesh = AssetManager::GetAsset<StaticMesh>(
                            entity.GetComponent<StaticMeshComponent>().StaticMesh); mesh)
                        {
                            if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
                            {
                                if (m_ShowBoundingBoxSubmeshes)
                                {
                                    const auto& submeshIndices = mesh->GetSubmeshes();
                                    const auto& submeshes = meshSource->GetSubmeshes();
                                    for (uint32_t submeshIndex : submeshIndices)
                                    {
                                        glm::mat4 transform = m_CurrentScene->GetWorldSpaceTransformMatrix(entity);
                                        const AABB& aabb = submeshes[submeshIndex].BoundingBox;
                                        m_Renderer2D->DrawAABB(aabb, transform * submeshes[submeshIndex].Transform,
                                                               glm::vec4{1.0f, 1.0f, 1.0f, 1.0f});
                                    }
                                }
                                else
                                {
                                    glm::mat4 transform = m_CurrentScene->GetWorldSpaceTransformMatrix(entity);
                                    const AABB& aabb = meshSource->GetBoundingBox();
                                    m_Renderer2D->DrawAABB(aabb, transform, glm::vec4{1.0f, 1.0f, 1.0f, 1.0f});
                                }
                            }
                        }
                    }
                }
            }
            else
            {
                auto dynamicMeshEntities = m_CurrentScene->GetAllEntitiesWith<SubmeshComponent>();
                for (auto e : dynamicMeshEntities)
                {
                    Entity entity = {e, m_CurrentScene.Raw()};
                    glm::mat4 transform = m_CurrentScene->GetWorldSpaceTransformMatrix(entity);
                    if (auto mesh = AssetManager::GetAsset<Mesh>(entity.GetComponent<SubmeshComponent>().Mesh); mesh)
                    {
                        if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
                        {
                            const AABB& aabb = meshSource->GetBoundingBox();
                            m_Renderer2D->DrawAABB(aabb, transform, glm::vec4{1.0f, 1.0f, 1.0f, 1.0f});
                        }
                    }
                }

                auto staticMeshEntities = m_CurrentScene->GetAllEntitiesWith<StaticMeshComponent>();
                for (auto e : staticMeshEntities)
                {
                    Entity entity = {e, m_CurrentScene.Raw()};
                    glm::mat4 transform = m_CurrentScene->GetWorldSpaceTransformMatrix(entity);
                    if (auto mesh = AssetManager::GetAsset<StaticMesh>(
                        entity.GetComponent<StaticMeshComponent>().StaticMesh); mesh)
                    {
                        if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
                        {
                            const AABB& aabb = meshSource->GetBoundingBox();
                            m_Renderer2D->DrawAABB(aabb, transform, glm::vec4{1.0f, 1.0f, 1.0f, 1.0f});
                        }
                    }
                }
            }
        }

        if (m_ShowIcons)
        {
            {
                auto entities = m_CurrentScene->GetAllEntitiesWith<PointLightComponent>();
                for (auto e : entities)
                {
                    Entity entity = {e, m_CurrentScene.Raw()};
                    m_Renderer2D->DrawQuadBillboard(m_CurrentScene->GetWorldSpaceTransform(entity).Translation,
                                                    {1.0f, 1.0f}, EditorResources::PointLightIcon);
                }
            }

            {
                auto entities = m_CurrentScene->GetAllEntitiesWith<SpotLightComponent>();
                for (auto e : entities)
                {
                    Entity entity = {e, m_CurrentScene.Raw()};
                    m_Renderer2D->DrawQuadBillboard(m_CurrentScene->GetWorldSpaceTransform(entity).Translation,
                                                    {1.0f, 1.0f}, EditorResources::SpotLightIcon);
                }
            }

            {
                auto entities = m_CurrentScene->GetAllEntitiesWith<CameraComponent>();
                for (auto e : entities)
                {
                    Entity entity = {e, m_CurrentScene.Raw()};
                    m_Renderer2D->DrawQuadBillboard(m_CurrentScene->GetWorldSpaceTransform(entity).Translation,
                                                    {1.0f, 1.0f}, EditorResources::CameraIcon);
                }
            }

            {
                auto entities = m_CurrentScene->GetAllEntitiesWith<AudioComponent>();
                for (auto e : entities)
                {
                    Entity entity = {e, m_CurrentScene.Raw()};
                    m_Renderer2D->DrawQuadBillboard(m_CurrentScene->GetWorldSpaceTransform(entity).Translation,
                                                    {1.0f, 1.0f}, EditorResources::AudioIcon);
                }
            }
        }

        const auto& selectedEntities = SelectionManager::GetSelections(SelectionContext::Scene);
        for (const auto& entityID : selectedEntities)
        {
            Entity entity = m_CurrentScene->GetEntityWithUUID(entityID);

            if (!entity.HasComponent<PointLightComponent>())
                continue;

            const auto& plc = entity.GetComponent<PointLightComponent>();
            glm::vec3 translation = m_CurrentScene->GetWorldSpaceTransform(entity).Translation;
            m_Renderer2D->DrawCircle(translation, {0.0f, 0.0f, 0.0f}, plc.Radius, glm::vec4(plc.Radiance, 1.0f));
            m_Renderer2D->DrawCircle(translation, {glm::radians(90.0f), 0.0f, 0.0f}, plc.Radius,
                                     glm::vec4(plc.Radiance, 1.0f));
            m_Renderer2D->DrawCircle(translation, {0.0f, glm::radians(90.0f), 0.0f}, plc.Radius,
                                     glm::vec4(plc.Radiance, 1.0f));
        }

        m_Renderer2D->EndScene();
    }

    static void ReplaceToken(std::string& str, const char* token, const std::string& value)
    {
        size_t pos = 0;
        while ((pos = str.find(token, pos)) != std::string::npos)
        {
            str.replace(pos, strlen(token), value);
            pos += strlen(token);
        }
    }

    // TODO: change for libraries
    void LibraryLayer::CreateLibrary(const std::filesystem::path& libraryPath)
    {
        if (!std::filesystem::exists(libraryPath))
        {
            std::filesystem::create_directories(libraryPath);
        }

        std::filesystem::copy("Resources/NewLibraryTemplate", libraryPath, std::filesystem::copy_options::recursive);
        std::filesystem::path almondRootDirectory = std::filesystem::absolute("./Resources").parent_path().string();
        std::string almondRootDirectoryString = almondRootDirectory.string();

        if (almondRootDirectory.stem().string() == "AlmondLibrary")
        {
            almondRootDirectoryString = almondRootDirectory.parent_path().string();
        }

        std::ranges::replace(almondRootDirectoryString, '\\', '/');

        {
            // premake5.lua
            std::ifstream stream(libraryPath / "premake5.lua");
            AL_CORE_VERIFY(stream.is_open())
            std::stringstream ss;
            ss << stream.rdbuf();
            stream.close();

            std::string str = ss.str();
            ReplaceToken(str, "$LIBRARY_NAME$", s_LibraryNameBuffer);

            std::ofstream ostream(libraryPath / "premake5.lua");
            ostream << str;
            ostream.close();
        }

        {
            // Library File
            std::ifstream stream(libraryPath / "Library.allib");
            AL_CORE_VERIFY(stream.is_open());
            std::stringstream ss;
            ss << stream.rdbuf();
            stream.close();

            std::string str = ss.str();
            ReplaceToken(str, "$LIBRARY_NAME$", s_LibraryNameBuffer);

            std::ofstream ostream(libraryPath / "Library.allib");
            ostream << str;
            ostream.close();

            std::string newLibraryFileName = std::string(s_LibraryNameBuffer) + ".allib";
            std::filesystem::rename(libraryPath / "Library.allib", libraryPath / newLibraryFileName);
        }

        std::filesystem::create_directories(libraryPath / "Assets" / "Audio");
        std::filesystem::create_directories(libraryPath / "Assets" / "Materials");
        std::filesystem::create_directories(libraryPath / "Assets" / "Meshes" / "Source");
        std::filesystem::create_directories(libraryPath / "Assets" / "Scenes");
        std::filesystem::create_directories(libraryPath / "Assets" / "Scripts" / "Binaries");
        std::filesystem::create_directories(libraryPath / "Assets" / "Textures");

        //NOTE (Tim) : Copying meshes from resources, change this in the future to just a vertex buffer thats built into 
        //			   the engine since we wouldn't really want to modify these meshes and hence there's no point to have gltf files...
        {
            std::filesystem::path originalFilePath = almondRootDirectoryString +
                "/AlmondLibrary/Resources/Meshes/Default";
            std::filesystem::path targetPath = libraryPath / "Assets" / "Meshes" / "Default" / "Source";
            AL_CORE_VERIFY(std::filesystem::exists(originalFilePath));

            for (const auto& dirEntry : std::filesystem::directory_iterator(originalFilePath))
            {
                std::filesystem::copy(dirEntry.path(), targetPath);
            }
        }

        {
            RecentLibrary libraryEntry;
            libraryEntry.Name = s_LibraryNameBuffer;
            libraryEntry.FilePath = (libraryPath / (std::string(s_LibraryNameBuffer) + ".allib")).string();
            libraryEntry.LastOpened = time(nullptr);
            m_UserPreferences->RecentLibraries[libraryEntry.LastOpened] = libraryEntry;

            UserPreferencesSerializer preferencesSerializer(m_UserPreferences);
            preferencesSerializer.Serialize(m_UserPreferences->FilePath);
        }

        Log::SetDefaultTagSettings();
        OpenLibrary(libraryPath.string() + "/" + std::string(s_LibraryNameBuffer) + ".allib");

        // Create and open start scene
        Library::GetEditorAssetManager()->CreateNewAsset<Scene>("Main.ascene", "Scenes");
        OpenScene((Library::GetActiveAssetDirectory() / Library::GetActive()->GetConfig().StartScene).string(), true);

        // Force refresh
        m_PanelManager->OnLibraryChanged(Library::GetActive());
        SaveLibrary();
    }

    void LibraryLayer::EmptyLibrary()
    {
        if (Library::GetActive())
        {
            CloseLibrary();
        }

        const Ref<Library> library = Ref<Library>::Create();
        Library::SetActive(library);

        m_PanelManager->OnLibraryChanged(library);
        NewScene();

        SelectionManager::DeselectAll();

        // Reset cameras
        m_EditorCamera = EditorCamera(45.0f, 1280.0f, 720.0f, 0.1f, 1000.0f);
        m_SecondEditorCamera = EditorCamera(45.0f, 1280.0f, 720.0f, 0.1f, 1000.0f);

        memset(s_LibraryNameBuffer, 0, MAX_LIBRARY_NAME_LENGTH);
        memset(s_OpenLibraryFilePathBuffer, 0, MAX_LIBRARY_FILEPATH_LENGTH);
        memset(s_NewLibraryFilePathBuffer, 0, MAX_LIBRARY_FILEPATH_LENGTH);
    }

    void LibraryLayer::UpdateCurrentLibrary()
    {
        std::filesystem::copy("Resources/NewLibraryTemplate/premake5.lua",
                              Library::GetLibraryDirectory() / "premake5.lua",
                              std::filesystem::copy_options::overwrite_existing);

        {
            // premake5.lua
            std::ifstream stream(Library::GetLibraryDirectory() / "premake5.lua");
            AL_CORE_VERIFY(stream.is_open());
            std::stringstream ss;
            ss << stream.rdbuf();
            stream.close();

            std::string str = ss.str();
            ReplaceToken(str, "$LIBRARY_NAME$", Library::GetLibraryName());

            std::ofstream ostream(Library::GetLibraryDirectory() / "premake5.lua");
            ostream << str;
            ostream.close();
        }
    }

    void LibraryLayer::OpenLibrary()
    {
        const std::filesystem::path filepath = FileSystem::OpenFileDialog({{"Almond Library", "allib"}});

        if (filepath.empty()) return;

        // stash the filepath away.  Actual opening of Library is deferred until it is "safe" to do so.
        strcpy(s_OpenLibraryFilePathBuffer, filepath.string().data());

        RecentLibrary libraryEntry;
        libraryEntry.Name = Utils::RemoveExtension(filepath.filename().string());
        libraryEntry.FilePath = filepath.string();
        libraryEntry.LastOpened = time(nullptr);

        for (auto it = m_UserPreferences->RecentLibraries.begin(); it != m_UserPreferences->RecentLibraries.end(); ++it)
        {
            if (it->second.Name == libraryEntry.Name)
            {
                m_UserPreferences->RecentLibraries.erase(it);
                break;
            }
        }

        m_UserPreferences->RecentLibraries[libraryEntry.LastOpened] = libraryEntry;

        UserPreferencesSerializer serializer(m_UserPreferences);
        serializer.Serialize(m_UserPreferences->FilePath);
    }

    void LibraryLayer::OpenLibrary(const std::filesystem::path& filepath)
    {
        if (!FileSystem::Exists(filepath))
        {
            AL_CORE_ERROR("Tried to open a library that doesn't exist. Library path: {0}", filepath);
            memset(s_OpenLibraryFilePathBuffer, 0, MAX_LIBRARY_FILEPATH_LENGTH);
            return;
        }

        if (Library::GetActive())
        {
            CloseLibrary();
        }

        Ref<Library> library = Ref<Library>::Create();
        LibrarySerializer serializer(library);
        serializer.Deserialize(filepath);

        Library::SetActive(library);

        m_PanelManager->OnLibraryChanged(library);

        bool hasScene = !library->GetConfig().StartScene.empty();
        if (hasScene)
        {
            hasScene = OpenScene((Library::GetActiveAssetDirectory() / library->GetConfig().StartScene).string(), true);
        }

        if (!hasScene)
        {
            NewScene();
        }

        SelectionManager::DeselectAll();

        // Reset cameras
        m_EditorCamera = EditorCamera(45.0f, 1280.0f, 720.0f, 0.1f, 1000.0f);
        m_SecondEditorCamera = EditorCamera(45.0f, 1280.0f, 720.0f, 0.1f, 1000.0f);

        memset(s_LibraryNameBuffer, 0, MAX_LIBRARY_NAME_LENGTH);
        memset(s_OpenLibraryFilePathBuffer, 0, MAX_LIBRARY_FILEPATH_LENGTH);
        memset(s_NewLibraryFilePathBuffer, 0, MAX_LIBRARY_FILEPATH_LENGTH);

        if (false && m_LibraryUpdateNeeded)
        {
            UpdateCurrentLibrary();
            m_ShowLibraryUpdatedPopup = true;
        }
    }

    void LibraryLayer::SaveLibrary()
    {
        if (!Library::GetActive())
        {
            AL_CORE_ASSERT(false) // TODO
        }

        auto library = Library::GetActive();
        LibrarySerializer serializer(library);
        serializer.Serialize(library->GetConfig().LibraryDirectory + "/" + library->GetConfig().LibraryFileName);

        m_PanelManager->Serialize();
        AudioEventsEditor::Serialize();
    }

    void LibraryLayer::CloseLibrary(bool unloadLibrary)
    {
        SaveLibrary();

        // There are several things holding references to the scene.
        // These all need to be set back to nullptr so that you end up with a zero reference count and the scene is destroyed.
        // If you do not do this, then after opening the new project (and possibly loading script assemblies that are un-related to the old scene)
        // you still have the old scene kicking around => Not ideal.
        // Of course you could just wait until all of these things (eventually) get pointed to the new scene, and then when the old scene is
        // finally decref'd to zero it will be destroyed.  However, that will be after the project has been closed, and the new project has
        // been opened, which is out of order.  Seems safter to make sure the old scene is cleaned up before closing project.
        m_PanelManager->SetSceneContext(nullptr);
        Application::Get().SetCurrentScene(nullptr);
        MiniAudioEngine::SetSceneContext(nullptr);
        AssetEditorPanel::SetSceneContext(nullptr);
        m_ViewportRenderer->SetScene(nullptr);
        m_SecondViewportRenderer->SetScene(nullptr);
        m_RuntimeScene = nullptr;
        m_CurrentScene = nullptr;

        // Check that m_EditorScene is the last one (so setting it null here will destroy the scene)
        AL_CORE_ASSERT(m_EditorScene->GetRefCount() == 1,
                       "Scene will not be destroyed after Library is closed - something is still holding scene refs!");
        m_EditorScene = nullptr;

        PhysicsLayerManager::ClearLayers();

        if (unloadLibrary)
        {
            Library::SetActive(nullptr);
        }
    }

    void LibraryLayer::NewScene(const std::string& name)
    {
        SelectionManager::DeselectAll();

        //ScriptEngine::SetSceneContext(nullptr, nullptr);
        m_EditorScene = Ref<Scene>::Create(name, true);
        m_PanelManager->SetSceneContext(m_EditorScene);
        Application::Get().SetCurrentScene(m_EditorScene);
        MiniAudioEngine::SetSceneContext(m_EditorScene);
        AssetEditorPanel::SetSceneContext(m_EditorScene);
        UpdateWindowTitle(name);
        m_SceneFilePath = std::string();

        m_EditorCamera = EditorCamera(45.0f, 1280.0f, 720.0f, 0.1f, 1000.0f);
        m_CurrentScene = m_EditorScene;

        if (m_ViewportRenderer)
            m_ViewportRenderer->SetScene(m_CurrentScene);
        if (m_SecondViewportRenderer)
            m_SecondViewportRenderer->SetScene(m_CurrentScene);
    }

    bool LibraryLayer::OpenScene()
    {
        const std::filesystem::path filepath = FileSystem::OpenFileDialog({{"Almond Library", "allib"}});
        if (!filepath.empty())
        {
            return OpenScene(filepath, true);
        }

        return false;
    }

    bool LibraryLayer::OpenScene(const std::filesystem::path& filepath, bool checkAutoSave)
    {
        if (!FileSystem::Exists(filepath))
        {
            AL_CORE_ERROR("Tried loading a non-existing scene: {0}", filepath);
            return false;
        }

        if (checkAutoSave)
        {
            auto filepathAuto = filepath;
            filepathAuto += ".auto";
            if (FileSystem::Exists(filepathAuto) && FileSystem::IsNewer(filepathAuto, filepath))
            {
                m_LoadAutoSavePopupData.FilePath = filepath.string();
                m_LoadAutoSavePopupData.FilePathAuto = filepathAuto.string();
                UI_ShowLoadAutoSavePopup();
                return false;
            }
        }

        if (m_SceneState == SceneState::Play)
            OnSceneStop();
        else if (m_SceneState == SceneState::Simulate)
            OnSceneStopSimulation();

        // NOTE(Peter): We set the scene context to nullptr here to make sure all old script entities have been destroyed
        Application::Get().SetCurrentScene(nullptr);

        Ref<Scene> newScene = Ref<Scene>::Create("New Scene", true);
        SceneSerializer serializer(newScene);
        serializer.Deserialize(filepath);
        m_EditorScene = newScene;
        m_SceneFilePath = filepath.string();
        std::ranges::replace(m_SceneFilePath, '\\', '/');
        if ((m_SceneFilePath.size() >= 5) && (m_SceneFilePath.substr(m_SceneFilePath.size() - 5) == ".auto"))
            m_SceneFilePath = m_SceneFilePath.substr(0, m_SceneFilePath.size() - 5);

        UpdateWindowTitle(newScene->GetName());
        m_PanelManager->SetSceneContext(m_EditorScene);
        Application::Get().SetCurrentScene(m_EditorScene);
        MiniAudioEngine::SetSceneContext(m_EditorScene);
        AssetEditorPanel::SetSceneContext(m_EditorScene);

        SelectionManager::DeselectAll();

        m_CurrentScene = m_EditorScene;

        if (m_ViewportRenderer)
            m_ViewportRenderer->SetScene(m_CurrentScene);
        if (m_SecondViewportRenderer)
            m_SecondViewportRenderer->SetScene(m_CurrentScene);

        return true;
    }

    bool LibraryLayer::OpenScene(const AssetMetadata& assetMetadata)
    {
        const std::filesystem::path workingDirPath = Library::GetActiveAssetDirectory() / assetMetadata.FilePath;
        return OpenScene(workingDirPath, true);
    }

    void LibraryLayer::SaveScene()
    {
        if (!m_SceneFilePath.empty())
        {
            SceneSerializer serializer(m_EditorScene);
            serializer.Serialize(m_SceneFilePath);

            m_TimeSinceLastSave = 0.0f;
        }
        else
        {
            SaveSceneAs();
        }
    }

    // Auto save the scene.
    // We save to different files so as not to overwrite the manually saved scene.
    // (the manually saved scene is the authoritative source, auto saved scene is just a backup)
    // If scene has never been saved, then do nothing (there is no nice option for where to save the scene to in this situation)
    void LibraryLayer::SaveSceneAuto()
    {
        if (!m_SceneFilePath.empty())
        {
            SceneSerializer serializer(m_EditorScene);
            serializer.Serialize(m_SceneFilePath + ".auto");
            // this isn't perfect as there is a non-zero chance (admittedly small) of overwriting some existing .auto file that the user actually wanted)

            // Need to save the audio command registry also, as otherwise there's a chance .auto saved scene refers to non-existent audio asset ids
            // Note that the main asset registry is saved whenever it is changed, so there should be no need to periodically auto save it.
            // TODO: JP. ACR shouldn't be coupled with the scene, it's scope is Project.
            if (auto& activeACR = AudioCommandRegistry::GetActive())
            {
                activeACR->WriteRegistryToFile(Library::GetAudioCommandsRegistryPath().string() + ".auto");
                AudioEventsEditor::Serialize();
            }

            m_TimeSinceLastSave = 0.0f;
        }
    }

    void LibraryLayer::SaveSceneAs()
    {
        std::filesystem::path filepath = FileSystem::SaveFileDialog({{"Hazel Scene (*.ascene)", "ascene"}});

        if (filepath.empty())
            return;

        if (!filepath.has_extension())
            filepath += SceneSerializer::DefaultExtension;

        SceneSerializer serializer(m_EditorScene);
        serializer.Serialize(filepath.string());

        std::filesystem::path path = filepath;
        UpdateWindowTitle(path.filename().string());
        m_SceneFilePath = filepath.string();
        std::ranges::replace(m_SceneFilePath, '\\', '/');
    }

    void LibraryLayer::UI_ShowWelcomePopup()
    {
        UI::ShowMessageBox("Welcome", [this]()
        {
            ImGui::Text("Welcome to Almond Library!");
            ImGui::Separator();
            ImGui::TextWrapped(
                "Almond Library is an early-stage interactive application and rendering engine for Windows.");
            ImGui::TextWrapped("Please report bugs by opening an issue on the Almond.");

            if (ImGui::Button("OK"))
            {
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine(250.0f);
            ImGui::TextUnformatted("Don't Show Again");
            ImGui::SameLine(365.0f);
            bool dontShowAgain = !m_UserPreferences->ShowWelcomeScreen;
            if (ImGui::Checkbox("##dont_show_again", &dontShowAgain))
            {
                m_UserPreferences->ShowWelcomeScreen = !dontShowAgain;
                UserPreferencesSerializer serializer(m_UserPreferences);
                serializer.Serialize(m_UserPreferences->FilePath);
            }
        }, 400);
    }

    void LibraryLayer::UI_ShowAboutPopup()
    {
        UI::ShowMessageBox("About Almond Library", []
        {
            UI::Fonts::PushFont("Large");
            ImGui::Text("Almond Library " AL_VERSION);
            UI::Fonts::PopFont();

            ImGui::Separator();
            ImGui::TextWrapped(
                "Almond is an interactive 3D development platform made by Studio Cherno and community volunteers.");
            ImGui::Separator();

            UI::Fonts::PushFont("Bold");
            ImGui::Text("Almond Library Team");
            UI::Fonts::PopFont();
            ImGui::Text("Vlayd Detect");
            ImGui::Separator();

            ImGui::TextUnformatted("For more info, visit: https://AlmondLibrary.com/");

            ImGui::Separator();

            UI::Fonts::PushFont("Bold");
            ImGui::TextUnformatted("Third-Party Info");
            UI::Fonts::PopFont();

            ImGui::Text("ImGui Version: %s (%d)", IMGUI_VERSION, IMGUI_VERSION_NUM);
            ImGui::TextColored(ImVec4{0.7f, 0.7f, 0.7f, 1.0f},
                               "This software contains source code provided by NVIDIA Corporation.");

            if (ImGui::Button("OK"))
            {
                ImGui::CloseCurrentPopup();
            }
        });
    }

    void LibraryLayer::UI_BuildAssetPackDialog()
    {
        if (m_AssetPackFuture.valid())
        {
            using namespace std::chrono_literals;
            auto status = m_AssetPackFuture.wait_for(0s);
            if (status == std::future_status::ready)
            {
                try
                {
                    // note: result is currently always nullptr, but the point is that if there was an exception during asset pack build, get() propagates that exception.
                    auto result = m_AssetPackFuture.get();
                    const std::filesystem::path assetPackPath = Library::GetActiveAssetDirectory() / "AssetPack.aap";
                    m_AssetPackBuildMessage = std::format("Successfully built Asset Pack ({})", assetPackPath.string());
                    AL_CONSOLE_LOG_INFO(m_AssetPackBuildMessage);
                }
                catch (...)
                {
                    m_AssetPackBuildMessage = "Failed to build Asset Pack.";
                    AL_CONSOLE_LOG_ERROR(m_AssetPackBuildMessage);
                }
                if (m_AssetPackThread.joinable())
                    m_AssetPackThread.join();

                m_ConsolePanel->SetProgress(m_AssetPackBuildMessage, m_AssetPackBuildProgress);
                m_AssetPackFuture = {};

                if (m_BuildAllInProgress)
                {
                    AL_CONSOLE_LOG_INFO("Build All complete.");
                    m_BuildAllInProgress = false;
                }
            }
            else
            {
                m_ConsolePanel->SetProgress("Building Asset Pack", m_AssetPackBuildProgress);
            }
        }

#if 0
        if (m_OpenAssetPackDialog)
        {
            ImGui::OpenPopup("Building Asset Pack");
            m_OpenAssetPackDialog = false;
            m_AssetPackBuildMessage.clear();
        }

        if (!m_OpenAssetPackDialog && !ImGui::IsPopupOpen("Building Asset Pack") && m_AssetPackBuildProgress < 1.0f &&
            m_AssetPackBuildProgress > 0.0f)
            ImGui::OpenPopup("Building Asset Pack");

        if (ImGui::BeginPopupModal("Building Asset Pack", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            float progress = m_AssetPackBuildProgress;
            ImGui::ProgressBar(progress, ImVec2(0, 0));
            if (!m_AssetPackBuildMessage.empty())
            {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
#endif
    }

    void LibraryLayer::UI_ShowCreateAssetsFromMeshSourcePopup()
    {
        AL_CORE_ASSERT(m_CreateNewMeshPopupData.MeshToCreate);

        UI::ShowMessageBox("Create Assets From Mesh Source", [this]()
        {
            static bool includeAssetTypeInPaths = true;
            static bool includeSceneNameInPaths = false;
            static bool includeAssetNameInAnimationNames = false;
            static bool useAssetNameAsAnimationNames = false;
            static bool overwriteExistingFiles = false;
            static AssetHandle dccHandle = 0;
            static bool doImportStaticMesh = false;
            static bool isStaticMeshPathOK = true;
            static bool doImportDynamicMesh = false;
            static bool isDynamicMeshPathOK = true;
            static bool doImportSkeleton = false;
            static bool isSkeletonPathOK = true;
            static std::vector<std::string> animationNames;
            static std::vector<bool> doImportAnimations;
            static std::vector<bool> isAnimationPathOK;
            static std::vector<bool> isAnimationSkeletonOK;
            static std::vector<AssetHandle> skeletonAssets;
            static std::vector<bool> rootMotionMasks;
            static std::vector<int32_t> rootBones;
            static std::vector<glm::bvec3> rootTranslationMasks;
            static std::vector<glm::bvec3> rootRotationMasks;
            static std::vector<bool> rootMotionDiscards;
            static bool doCreateAnimationGraph = false;
            static bool isAnimationGraphPathOK = true;
            static bool doGenerateStaticMeshColliders = true;
            static bool doGenerateDynamciMeshColliders = false;
            static bool activateSearchWidget = false;

            static int32_t firstSelectedRowLeft = -1;
            static int32_t lastSelectedRowLeft = -1;
            static bool shiftSelectionRunningLeft = false;
            static ImVector<int> selectedIDsLeft;
            static std::string searchedStringLeft;

            static int32_t firstSelectedRowRight = -1;
            static int32_t lastSelectedRowRight = -1;
            static bool shiftSelectionRunningRight = false;
            static ImVector<int> selectedIDsRight;
            static std::string searchedStringRight;

            const AssetMetadata& assetData = Library::GetEditorAssetManager()->GetMetadata(
                m_CreateNewMeshPopupData.MeshToCreate->Handle);

            // note: This is inadequate to 100% guarantee a valid filename.
            //       However doing so (and in a way portable between Windows/Linux) is a bit of a rabbit hole.
            //       This will do for now.
            auto sanitiseFileName = [](std::string filename)
            {
                std::string invalidChars = "/:?\"<>|\\";
                filename = Utils::String::TrimWhitespace(filename);
                for (char& c : filename)
                {
                    if (invalidChars.find(c) != std::string::npos)
                    {
                        c = '_';
                    }
                }

                return filename;
            };

            auto makeAssetFileName = [&](int itemID, std::string_view name)
            {
                std::string filename;
                switch (itemID)
                {
                case -1:
                case -2:
                case -3:
                case -4: filename = assetData.FilePath.stem().string();
                    break;
                default:
                    if (name.empty())
                    {
                        filename = std::format("{} - {}", assetData.FilePath.stem().string(), itemID);
                    }
                    else
                    {
                        filename = name;
                    }
                    filename = sanitiseFileName(name.empty()
                                                    ? std::format("{} - {}", assetData.FilePath.stem().string(),
                                                                  itemID)
                                                    : name.data());
                    if (includeAssetNameInAnimationNames)
                    {
                        filename = std::format("{} - {}", assetData.FilePath.stem().string(), filename);
                    }
                }

                AssetType assetType = AssetType::None;
                switch (itemID)
                {
                case -1: assetType = AssetType::StaticMesh;
                    break;
                case -2: assetType = AssetType::Mesh;
                    break;
                case -3: assetType = AssetType::Skeleton;
                    break;
                case -4: assetType = AssetType::AnimationGraph;
                    break;
                default: assetType = AssetType::Animation;
                }
                filename += Library::GetEditorAssetManager()->GetDefaultExtensionForAssetType(assetType);

                return filename;
            };

            // reset everything for import of new DCC
            if (assetData.Handle != dccHandle)
            {
                dccHandle = assetData.Handle;
                doImportStaticMesh = false;
                isStaticMeshPathOK = true;
                doImportDynamicMesh = false;
                doImportSkeleton = false;
                animationNames = m_CreateNewMeshPopupData.MeshToCreate->GetAnimationNames();
                doImportAnimations = std::vector<bool>(animationNames.size(), false);
                isAnimationPathOK = std::vector<bool>(animationNames.size(), true);
                isAnimationSkeletonOK = std::vector<bool>(animationNames.size(),
                                                          m_CreateNewMeshPopupData.MeshToCreate->HasSkeleton());
                skeletonAssets = std::vector<AssetHandle>(animationNames.size(), 0);
                rootMotionMasks = std::vector<bool>(animationNames.size(), false);
                rootBones = std::vector<int32_t>(animationNames.size(), 0);
                rootTranslationMasks = std::vector<glm::bvec3>(animationNames.size(), glm::bvec3{false, false, false});
                rootRotationMasks = std::vector<glm::bvec3>(animationNames.size(), glm::bvec3{ false, false, false });
                rootMotionDiscards = std::vector<bool>(animationNames.size(), false);
                doCreateAnimationGraph = false;
                isAnimationGraphPathOK = true;
                doGenerateStaticMeshColliders = true;
                doGenerateDynamciMeshColliders = false;
                m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer = std::vector<std::string>(
                    animationNames.size(), "");

                m_CreateNewMeshPopupData.CreateStaticMeshFilenameBuffer = makeAssetFileName(-1, "");
                m_CreateNewMeshPopupData.CreateDynamicMeshFilenameBuffer = makeAssetFileName(-2, "");
                m_CreateNewMeshPopupData.CreateSkeletonFilenameBuffer = makeAssetFileName(-3, "");
                m_CreateNewMeshPopupData.CreateGraphFilenameBuffer = makeAssetFileName(-4, "");
                for (int i = 0; i < animationNames.size(); ++i)
                {
                    m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[i] = makeAssetFileName(i, animationNames[i]);
                }
                selectedIDsLeft.clear();
                selectedIDsRight.clear();
                shiftSelectionRunningLeft = false;
                shiftSelectionRunningRight = false;
                firstSelectedRowLeft = -1;
                lastSelectedRowLeft = -1;
                firstSelectedRowRight = -1;
                lastSelectedRowRight = -1;
            }

            ImGui::TextWrapped(
                "This file must be converted into Hazel assets before it can be added to the scene.  "
                "Items that can be converted into Hazel assets are listed on the left.  Select the items you want, then click the 'Add' "
                "button to move them into the list on the right.  "
                "The list on the right shows the Hazel assets that will be created.  You can select items in that list to further edit "
                "settings (or 'Remove' them from the list).  If there are any problems, they will be highlighted in red.  "
                "When you are ready, click 'Create' to create the assets."
            );

            ImGui::AlignTextToFramePadding();

            ImGui::Spacing();

            bool checkFilePaths = false;
            if (UI::Checkbox("Include asset type in asset paths", &includeAssetTypeInPaths))
            {
                checkFilePaths = true;
            }
            if (UI::Checkbox("Include scene name in asset paths", &includeSceneNameInPaths))
            {
                checkFilePaths = true;
            }
            if (UI::Checkbox("Include asset name in animation names", &includeAssetNameInAnimationNames))
            {
                if (includeAssetNameInAnimationNames)
                {
                    // Prepend asset name to animation names)
                    for (int i = 0; i < m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer.size(); ++i)
                    {
                        m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[i] = std::format(
                            "{} - {}", assetData.FilePath.stem().string(),
                            m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[i]);
                    }
                }
                else
                {
                    // Remove asset name prefix from animation names (if user hasn't already edited it away)
                    for (int i = 0; i < m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer.size(); ++i)
                    {
                        std::string filename = m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[i];
                        std::string assetName = assetData.FilePath.stem().string();
                        if (filename.find(assetName) == 0)
                        {
                            filename = filename.substr(assetName.size());
                            filename = Utils::String::TrimWhitespace(filename);
                            if (!filename.empty() && filename[0] == '-')
                            {
                                filename = filename.substr(1);
                            }
                            filename = Utils::String::TrimWhitespace(filename);
                        }
                        m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[i] = filename;
                    }
                }
                checkFilePaths = true;
            }

            {
                UI::ScopedDisable disable(includeAssetNameInAnimationNames);
                if (UI::Checkbox("Use asset name as animation names", &useAssetNameAsAnimationNames))
                {
                    if (useAssetNameAsAnimationNames)
                    {
                        // Set animation names to asset name
                        if (m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer.size() == 1)
                        {
                            m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[0] = assetData.FilePath.stem().
                                string() + Library::GetEditorAssetManager()->GetDefaultExtensionForAssetType(
                                    AssetType::Animation);
                        }
                        else
                        {
                            for (int i = 0; i < m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer.size(); ++i)
                            {
                                m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[i] = std::format(
                                    "{} - {}",
                                    assetData.FilePath.stem().string() + Library::GetEditorAssetManager()->
                                    GetDefaultExtensionForAssetType(AssetType::Animation), i);
                            }
                        }
                    }
                    else
                    {
                        // Reset animation names to original
                        for (int i = 0; i < m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer.size(); ++i)
                        {
                            m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[i] = makeAssetFileName(
                                i, animationNames[i]);
                        }
                    }
                    checkFilePaths = true;
                }
            }

            if (UI::Checkbox("Overwrite existing files", &overwriteExistingFiles))
            {
                checkFilePaths = true;
            }

            auto makeAssetPath = [&](int itemID)
            {
                std::string assetTypePath;
                std::string sceneNamePath;

                if (includeAssetTypeInPaths)
                {
                    switch (itemID)
                    {
                    case -1:
                    case -2: assetTypePath = Library::GetActive()->GetMeshPath().lexically_relative(
                            Library::GetActive()->GetAssetDirectory()).string();
                        break;
                    default: assetTypePath = Library::GetActive()->GetAnimationPath().lexically_relative(
                            Library::GetActive()->GetAssetDirectory()).string();
                        break;
                    }
                }

                if (includeSceneNameInPaths)
                {
                    sceneNamePath = m_CurrentScene->GetName();
                }

                return std::format("{0}{1}{2}", assetTypePath,
                                   assetTypePath.empty() || sceneNamePath.empty() ? "" : "/", sceneNamePath);
            };

            std::unordered_set<std::string> paths;
            auto checkPath = [&](bool doImport, int itemID, const std::string& filename, bool& isPathOK)
            {
                if (doImport)
                {
                    auto assetDir = makeAssetPath(itemID);
                    auto assetPath = assetDir + "/" + filename;
                    isPathOK = !FileSystem::Exists(Library::GetActive()->GetAssetDirectory() / assetPath);

                    // asset path must be unique over all assets that are going to be created
                    if (paths.contains(assetPath))
                    {
                        isPathOK = false;
                    }
                    else
                    {
                        paths.insert(assetPath);
                    }
                }
            };

            if (checkFilePaths)
            {
                paths.clear();
                checkPath(doImportStaticMesh, -1, m_CreateNewMeshPopupData.CreateStaticMeshFilenameBuffer,
                          isStaticMeshPathOK);
                checkPath(doImportDynamicMesh, -2, m_CreateNewMeshPopupData.CreateDynamicMeshFilenameBuffer,
                          isDynamicMeshPathOK);
                checkPath(doImportSkeleton, -3, m_CreateNewMeshPopupData.CreateSkeletonFilenameBuffer,
                          isSkeletonPathOK);
                checkPath(doCreateAnimationGraph, -4, m_CreateNewMeshPopupData.CreateGraphFilenameBuffer,
                          isAnimationGraphPathOK);

                for (int i = 0; i < animationNames.size(); ++i)
                {
                    bool temp = isAnimationPathOK[i];
                    checkPath(doImportAnimations[i], i, m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[i],
                              temp);
                    isAnimationPathOK[i] = temp;
                }
            }

            ImGuiTableFlags tableFlags = ImGuiTableFlags_Resizable
                | ImGuiTableFlags_SizingFixedFit
                | ImGuiTableFlags_PadOuterX
                | ImGuiTableFlags_NoHostExtendY
                | ImGuiTableFlags_NoBordersInBodyUntilResize;

            UI::ScopedColor tableBg(ImGuiCol_ChildBg, Colors::Theme::backgroundDark);
            auto tableSizeOuter = ImVec2{ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y - 50.0f};
            if (ImGui::BeginTable("##CreateNewAssets-Layout", 3, tableFlags, tableSizeOuter))
            {
                ImGui::TableSetupColumn("Items", ImGuiTableColumnFlags_NoHeaderLabel, 300.0f);
                ImGui::TableSetupColumn("Buttons", ImGuiTableColumnFlags_NoHeaderLabel | ImGuiTableColumnFlags_NoResize,
                                        100);
                ImGui::TableSetupColumn(
                    "Create", ImGuiTableColumnFlags_NoHeaderLabel | ImGuiTableColumnFlags_WidthStretch);

                ImGui::TableNextRow();

                auto itemTable = [&](std::string_view tableName, ImVec2 tableSize, bool isAssetList,
                                     std::string& searchedString, ImVector<int>& selectedIDs, int32_t& firstSelectedRow,
                                     int32_t& lastSelectedRow, bool& shiftSelectionRunning)
                {
                    UI::ScopedID id(tableName.data());

                    auto addItem = [&](int itemID, std::string_view name, const std::string& searchedString,
                                       bool isAsset, ImVector<int>& selectedIDs, int32_t& firstSelectedRow,
                                       int32_t& lastSelectedRow, bool& shiftSelectionRunning,
                                       std::string_view errorMessage)
                    {
                        bool checkPaths = false;

                        if (!UI::IsMatchingSearch(name.data(), searchedString))
                        {
                            return checkPaths;
                        }

                        constexpr float edgeOffset = 4.0f;
                        constexpr float rowHeight = 21.0f;
                        constexpr float iconSize = 16.0f;

                        UI::ScopedID id(itemID);

                        // ImGui item height tweaks
                        auto* window = ImGui::GetCurrentWindow();
                        window->DC.CurrLineSize.y = rowHeight;
                        //---------------------------------------------

                        ImGui::TableNextRow(0, rowHeight);
                        ImGui::TableNextColumn();

                        window->DC.CurrLineTextBaseOffset = 3.0f;

                        const ImVec2 rowAreaMin = ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), 0).Min;
                        const ImVec2 rowAreaMax = {
                            ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), ImGui::TableGetColumnCount() - 1).Max.x,
                            rowAreaMin.y + rowHeight
                        };

                        const bool isSelected = selectedIDs.contains(itemID);

                        ImGuiTreeNodeFlags flags = (isSelected ? ImGuiTreeNodeFlags_Selected : 0) | (
                            isAsset ? 0 : ImGuiTreeNodeFlags_SpanAvailWidth) | ImGuiTreeNodeFlags_Leaf;

                        auto assetPath = makeAssetPath(itemID);
                        auto toAssetText = std::format("--> {}/", assetPath);
                        auto textSize = ImGui::CalcTextSize((std::string(name) + toAssetText).data());

                        auto buttonMin = rowAreaMin;
                        auto buttonMax = isAsset
                                             ? ImVec2{
                                                 buttonMin.x + textSize.x + iconSize + 8.0f, buttonMin.y + rowHeight
                                             }
                                             : rowAreaMax;

                        bool isRowHovered, held;
                        bool isRowClicked = ImGui::ButtonBehavior(ImRect{buttonMin, buttonMax}, ImGui::GetID("button"),
                                                                  &isRowHovered, &held,
                                                                  ImGuiButtonFlags_AllowItemOverlap |
                                                                  ImGuiButtonFlags_PressedOnClickRelease |
                                                                  ImGuiButtonFlags_MouseButtonLeft);
                        //ImGui::SetItemAllowOverlap();

                        // Row colouring
                        //--------------
                        auto fillRowWithColour = [rowAreaMin, rowAreaMax](const ImColor& color)
                        {
                            ImGui::RenderFrame(rowAreaMin, rowAreaMax, color, false, 0.0f);
                        };

                        if (isSelected)
                        {
                            fillRowWithColour(Colors::Theme::selection);
                        }
                        else if (isRowHovered)
                        {
                            fillRowWithColour(Colors::Theme::groupHeader);
                        }

                        // Row content
                        // -----------
                        Ref<Texture2D> icon = (itemID == -1)
                                                  ? EditorResources::StaticMeshIcon
                                                  : (itemID == -2)
                                                  ? EditorResources::MeshIcon
                                                  : (itemID == -3)
                                                  ? EditorResources::SkeletonIcon
                                                  : EditorResources::AnimationIcon;

                        ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), 0);
                        UI::ShiftCursorX(edgeOffset);
                        UI::Image(icon, {16, 16});
                        ImGui::SameLine();
                        UI::ShiftCursorY(-2.0f);

                        if (!errorMessage.empty())
                        {
                            ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::textError);
                        }
                        else if (isSelected)
                        {
                            ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::backgroundDark);
                            // TODO: selected text color!
                        }

                        ImGui::TextUnformatted(name.data());

                        if (!errorMessage.empty() && ImGui::IsItemHovered())
                        {
                            ImGui::SetTooltip(errorMessage.data());
                        }

                        if (!errorMessage.empty() || isSelected)
                        {
                            ImGui::PopStyleColor();
                        }

                        if (isAsset)
                        {
                            ImGui::SameLine();
                            ImGui::TextDisabled(toAssetText.c_str());

                            std::string fileName;
                            bool isPathOK = true;
                            switch (itemID)
                            {
                            case -1:
                                fileName = m_CreateNewMeshPopupData.CreateStaticMeshFilenameBuffer;
                                isPathOK = isStaticMeshPathOK;
                                break;
                            case -2:
                                fileName = m_CreateNewMeshPopupData.CreateDynamicMeshFilenameBuffer;
                                isPathOK = isDynamicMeshPathOK;
                                break;
                            case -3:
                                fileName = m_CreateNewMeshPopupData.CreateSkeletonFilenameBuffer;
                                isPathOK = isSkeletonPathOK;
                                break;
                            case -4:
                                fileName = m_CreateNewMeshPopupData.CreateGraphFilenameBuffer;
                                isPathOK = isAnimationGraphPathOK;
                                break;
                            default:
                                fileName = m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[itemID];
                                isPathOK = isAnimationPathOK[itemID];
                            }

                            if (!isPathOK)
                            {
                                ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::textError);
                            }

                            ImGui::SameLine();
                            ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - edgeOffset);
                            if (UI::InputText("##AssetFileName", &fileName))
                            {
                                fileName = sanitiseFileName(fileName);
                                switch (itemID)
                                {
                                case -1:
                                    m_CreateNewMeshPopupData.CreateStaticMeshFilenameBuffer = fileName;
                                    checkPaths = true;
                                    break;
                                case -2:
                                    m_CreateNewMeshPopupData.CreateDynamicMeshFilenameBuffer = fileName;
                                    checkPaths = true;
                                    break;
                                case -3:
                                    m_CreateNewMeshPopupData.CreateSkeletonFilenameBuffer = fileName;
                                    checkPaths = true;
                                    break;
                                case -4:
                                    m_CreateNewMeshPopupData.CreateGraphFilenameBuffer = fileName;
                                    checkPaths = true;
                                    break;
                                default:
                                    m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[itemID] = fileName;
                                    checkPaths = true;
                                }
                            }

                            if (!isPathOK)
                            {
                                if (errorMessage.empty())
                                {
                                    if (ImGui::IsItemHovered())
                                    {
                                        ImGui::SetTooltip("Already existing file will be overwritten.");
                                    }
                                }

                                ImGui::PopStyleColor();
                            }
                        }

                        // Row selection
                        // -------------
                        int32_t rowIndex = ImGui::TableGetRowIndex();
                        if (rowIndex >= firstSelectedRow && rowIndex <= lastSelectedRow && !isSelected &&
                            shiftSelectionRunning)
                        {
                            selectedIDs.push_back(itemID);

                            if (selectedIDs.size() == (lastSelectedRow - firstSelectedRow) + 1)
                            {
                                shiftSelectionRunning = false;
                            }
                        }

                        if (isRowClicked)
                        {
                            bool ctrlDown = Input::IsKeyDown(KeyCode::LeftControl) || Input::IsKeyDown(
                                KeyCode::RightControl);
                            bool shiftDown = Input::IsKeyDown(KeyCode::LeftShift) || Input::IsKeyDown(
                                KeyCode::RightShift);
                            if (shiftDown && selectedIDs.size() > 0)
                            {
                                selectedIDs.clear();

                                if (rowIndex < firstSelectedRow)
                                {
                                    lastSelectedRow = firstSelectedRow;
                                    firstSelectedRow = rowIndex;
                                }
                                else
                                {
                                    lastSelectedRow = rowIndex;
                                }

                                shiftSelectionRunning = true;
                            }
                            else if (!ctrlDown || shiftDown)
                            {
                                selectedIDs.clear();
                                selectedIDs.push_back(itemID);
                                firstSelectedRow = rowIndex;
                                lastSelectedRow = -1;
                            }
                            else
                            {
                                if (isSelected)
                                {
                                    selectedIDs.find_erase_unsorted(itemID);
                                }
                                else
                                {
                                    selectedIDs.push_back(itemID);
                                }
                            }

                            ImGui::FocusWindow(ImGui::GetCurrentWindow());
                        }

                        return checkPaths;
                    };

                    constexpr float edgeOffset = 4.0f;
                    const float rowHeight = 21.0f;

                    UI::ShiftCursorX(edgeOffset * 3.0f);
                    UI::ShiftCursorY(edgeOffset * 2.0f);

                    tableSize = ImVec2{tableSize.x - edgeOffset * 3.0f, tableSize.y - edgeOffset * 2.0f};

                    if (ImGui::BeginTable("##Items", 1, ImGuiTableFlags_NoPadInnerX | ImGuiTableFlags_ScrollY,
                                          tableSize))
                    {
                        ImGui::TableSetupScrollFreeze(0, 2);
                        ImGui::TableSetupColumn(tableName.data());

                        // Header
                        ImGui::TableNextRow(ImGuiTableRowFlags_Headers, 22.0f);
                        {
                            const ImU32 colActive = UI::ColorWithMultipliedValue(Colors::Theme::groupHeader, 1.2f);
                            UI::ScopedColorStack headerColours(
                                ImGuiCol_HeaderHovered, colActive,
                                ImGuiCol_HeaderActive, colActive
                            );

                            ImGui::TableSetColumnIndex(0);
                            {
                                const char* columnName = ImGui::TableGetColumnName(0);
                                UI::ScopedID columnID(columnName);

                                UI::ShiftCursor(edgeOffset, edgeOffset * 2.0f);
                                ImVec2 cursorPos = ImGui::GetCursorPos();

                                UI::ShiftCursorY(-edgeOffset);
                                ImGui::BeginHorizontal(columnName, ImVec2{
                                                           ImGui::GetContentRegionAvail().x - edgeOffset * 3.0f, 0.0f
                                                       });
                                ImGui::Spring();
                                ImVec2 cursorPos2 = ImGui::GetCursorPos();
                                if (ImGui::Button("All"))
                                {
                                    // Could consider only adding one of static/dynamic mesh here.
                                    // But for now "All" means all!
                                    selectedIDs.clear();
                                    if (UI::IsMatchingSearch("Static Mesh", searchedString))
                                    {
                                        selectedIDs.push_back(-1);
                                    }
                                    if (UI::IsMatchingSearch("Dynamic Mesh", searchedString))
                                    {
                                        selectedIDs.push_back(-2);
                                    }
                                    if (UI::IsMatchingSearch("Skeleton", searchedString))
                                    {
                                        selectedIDs.push_back(-3);
                                    }
                                    if (UI::IsMatchingSearch("Default Animation Graph", searchedString))
                                    {
                                        selectedIDs.push_back(-4);
                                    }
                                    for (int i = 0; i < static_cast<int>(animationNames.size()); ++i)
                                    {
                                        if (UI::IsMatchingSearch(animationNames[i], searchedString))
                                        {
                                            selectedIDs.push_back(i);
                                        }
                                    }
                                }
                                ImGui::Spacing();
                                if (ImGui::Button("None"))
                                {
                                    selectedIDs.clear();
                                }
                                ImGui::EndHorizontal();

                                ImGui::SetCursorPos(cursorPos);
                                const ImRect bb = ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), 0);
                                ImGui::PushClipRect(bb.Min, ImVec2{bb.Min.x + cursorPos2.x, bb.Max.y + edgeOffset * 2},
                                                    false);
                                ImGui::TableHeader(columnName);
                                ImGui::PopClipRect();
                                UI::ShiftCursor(-edgeOffset, -edgeOffset * 2.0f);
                            }
                            ImGui::SetCursorPosX(ImGui::GetCurrentTable()->OuterRect.Min.x);
                            UI::Draw::Underline(true, 0.0f, 5.0f);
                        }

                        // Search Widget
                        // -------------
                        ImGui::TableNextRow();
                        ImGui::TableNextColumn();
                        UI::ShiftCursorX(edgeOffset);
                        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - edgeOffset);

                        UI::Widgets::SearchWidget(searchedString);

                        // List
                        // ----
                        {
                            UI::ScopedColorStack itemSelection(
                                ImGuiCol_Header, IM_COL32_DISABLE,
                                ImGuiCol_HeaderHovered, IM_COL32_DISABLE,
                                ImGuiCol_HeaderActive, IM_COL32_DISABLE
                            );

                            bool checkPaths = false;
                            auto alreadyExistsMessage =
                                "This file either already exists, or the filename is a duplicate of one of the other assets to be created.";

                            if (!m_CreateNewMeshPopupData.MeshToCreate->GetSubmeshes().empty())
                            {
                                if (doImportStaticMesh == isAssetList)
                                {
                                    auto errorMessage = isAssetList && (!overwriteExistingFiles && !isStaticMeshPathOK)
                                                            ? alreadyExistsMessage
                                                            : "";
                                    checkPaths = addItem(-1, "Static Mesh", searchedString, isAssetList, selectedIDs,
                                                         firstSelectedRow, lastSelectedRow, shiftSelectionRunning,
                                                         errorMessage);
                                }
                                if (doImportDynamicMesh == isAssetList)
                                {
                                    auto errorMessage = isAssetList && (!overwriteExistingFiles && !isDynamicMeshPathOK)
                                                            ? alreadyExistsMessage
                                                            : "";
                                    checkPaths = addItem(-2, "Dynamic Mesh", searchedString, isAssetList, selectedIDs,
                                                         firstSelectedRow, lastSelectedRow, shiftSelectionRunning,
                                                         errorMessage);
                                }
                            }

                            if (m_CreateNewMeshPopupData.MeshToCreate->HasSkeleton())
                            {
                                if (doImportSkeleton == isAssetList)
                                {
                                    auto errorMessage = isAssetList && (!overwriteExistingFiles && !isSkeletonPathOK)
                                                            ? alreadyExistsMessage
                                                            : "";
                                    checkPaths = addItem(-3, "Skeleton", searchedString, isAssetList, selectedIDs,
                                                         firstSelectedRow, lastSelectedRow, shiftSelectionRunning,
                                                         errorMessage);
                                }
                            }

                            for (uint32_t i = 0; i < static_cast<uint32_t>(animationNames.size()); ++i)
                            {
                                if (doImportAnimations[i] == isAssetList)
                                {
                                    auto errorMessage = "";
                                    if (isAssetList)
                                    {
                                        if (!overwriteExistingFiles && !isAnimationPathOK[i])
                                        {
                                            errorMessage = alreadyExistsMessage;
                                        }
                                        else if (!isAnimationSkeletonOK[i])
                                        {
                                            errorMessage =
                                                "This animation requires a skeleton.  Please select skeleton in 'Settings' section.";
                                        }
                                    }
                                    checkPaths = addItem(i, animationNames[i], searchedString, isAssetList, selectedIDs,
                                                         firstSelectedRow, lastSelectedRow, shiftSelectionRunning,
                                                         errorMessage);
                                }
                            }

                            if (!m_CreateNewMeshPopupData.MeshToCreate->GetSubmeshes().empty() && !animationNames.
                                empty())
                            {
                                if (doCreateAnimationGraph == isAssetList)
                                {
                                    auto errorMessage =
                                        isAssetList && (!overwriteExistingFiles && !isAnimationGraphPathOK)
                                            ? alreadyExistsMessage
                                            : "";
                                    checkPaths = addItem(-4, "Default Animation Graph", searchedString, isAssetList,
                                                         selectedIDs, firstSelectedRow, lastSelectedRow,
                                                         shiftSelectionRunning, errorMessage);
                                }
                            }

                            if (checkPaths)
                            {
                                paths.clear();
                                checkPath(doImportStaticMesh, -1,
                                          m_CreateNewMeshPopupData.CreateStaticMeshFilenameBuffer, isStaticMeshPathOK);
                                checkPath(doImportDynamicMesh, -2,
                                          m_CreateNewMeshPopupData.CreateDynamicMeshFilenameBuffer,
                                          isDynamicMeshPathOK);
                                checkPath(doImportSkeleton, -3, m_CreateNewMeshPopupData.CreateSkeletonFilenameBuffer,
                                          isSkeletonPathOK);
                                checkPath(doCreateAnimationGraph, -4,
                                          m_CreateNewMeshPopupData.CreateGraphFilenameBuffer, isAnimationGraphPathOK);

                                for (int i = 0; i < animationNames.size(); ++i)
                                {
                                    bool temp = isAnimationPathOK[i];
                                    checkPath(doImportAnimations[i], i,
                                              m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[i], temp);
                                    isAnimationPathOK[i] = temp;
                                }
                            }
                        }
                        ImGui::EndTable();
                    }
                };

                // Items in file
                // -------------
                ImGui::TableSetColumnIndex(0);
                itemTable(std::format("ITEMS IN: {}", assetData.FilePath.filename().string()),
                          {ImGui::GetContentRegionAvail().x, tableSizeOuter.y}, false, searchedStringLeft,
                          selectedIDsLeft, firstSelectedRowLeft, lastSelectedRowLeft, shiftSelectionRunningLeft);

                // Add/Remove Buttons
                // ------------------
                ImGui::TableSetColumnIndex(1);

                ImGui::BeginVertical("##Buttons", ImVec2(100.0f, ImGui::GetContentRegionAvail().y));
                ImGui::Spring(0.25f);
                if (UI::Button("Add -->"))
                {
                    for (int i = 0; i < selectedIDsLeft.size(); ++i)
                    {
                        paths.clear();
                        int id = selectedIDsLeft[i];
                        if (id == -1)
                        {
                            doImportStaticMesh = true;
                        }
                        else if (id == -2)
                        {
                            doImportDynamicMesh = true;
                        }
                        else if (id == -3)
                        {
                            doImportSkeleton = true;
                        }
                        else if (id == -4)
                        {
                            doCreateAnimationGraph = true;
                        }
                        else if (id >= 0 && id < static_cast<int>(animationNames.size()))
                        {
                            doImportAnimations[id] = true;
                            bool temp = isAnimationPathOK[id];
                            checkPath(doImportAnimations[id], id,
                                      m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[id], temp);
                            isAnimationPathOK[id] = temp;
                        }
                    }
                    selectedIDsLeft.clear();

                    // Check that paths of all assets we are going to create are unique
                    paths.clear();
                    checkPath(doImportStaticMesh, -1, m_CreateNewMeshPopupData.CreateStaticMeshFilenameBuffer,
                              isStaticMeshPathOK);
                    checkPath(doImportDynamicMesh, -2, m_CreateNewMeshPopupData.CreateDynamicMeshFilenameBuffer,
                              isDynamicMeshPathOK);
                    checkPath(doImportSkeleton, -3, m_CreateNewMeshPopupData.CreateSkeletonFilenameBuffer,
                              isSkeletonPathOK);
                    checkPath(doCreateAnimationGraph, -4, m_CreateNewMeshPopupData.CreateGraphFilenameBuffer,
                              isAnimationGraphPathOK);

                    for (int i = 0; i < animationNames.size(); ++i)
                    {
                        bool temp = isAnimationPathOK[i];
                        checkPath(doImportAnimations[i], i, m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[i],
                                  temp);
                        isAnimationPathOK[i] = temp;
                    }
                }
                ImGui::Spacing();
                ImGui::Spacing();
                if (UI::Button("<-- Remove"))
                {
                    for (int i = 0; i < selectedIDsRight.size(); ++i)
                    {
                        int id = selectedIDsRight[i];
                        if (id == -1)
                        {
                            doImportStaticMesh = false;
                        }
                        else if (id == -2)
                        {
                            doImportDynamicMesh = false;
                        }
                        else if (id == -3)
                        {
                            doImportSkeleton = false;
                        }
                        else if (id == -4)
                        {
                            doCreateAnimationGraph = false;
                        }
                        else if (id >= 0 && id < static_cast<int>(animationNames.size()))
                        {
                            doImportAnimations[id] = false;
                        }
                    }
                    selectedIDsRight.clear();
                }
                ImGui::Spring(1.0f);
                ImGui::EndVertical();

                // Skeletons OK?
                // ------------
                bool skeletonOK = true;
                if (!m_CreateNewMeshPopupData.MeshToCreate->HasSkeleton())
                {
                    for (uint32_t i = 0; i < static_cast<uint32_t>(animationNames.size()); ++i)
                    {
                        isAnimationSkeletonOK[i] = true;
                        if (doImportAnimations[i])
                        {
                            if (skeletonAssets[i] == 0)
                            {
                                skeletonOK = false;
                                isAnimationSkeletonOK[i] = false;
                            }
                            else
                            {
                                if (auto skeletonAsset = AssetManager::GetAsset<SkeletonAsset>(skeletonAssets[i]);
                                    skeletonAsset)
                                {
                                    if (!m_CreateNewMeshPopupData.MeshToCreate->IsCompatibleSkeleton(
                                        animationNames[i], skeletonAsset->GetSkeleton()))
                                    {
                                        skeletonOK = false;
                                        isAnimationSkeletonOK[i] = false;
                                    }
                                }
                                else
                                {
                                    skeletonOK = false;
                                    isAnimationSkeletonOK[i] = false;
                                }
                            }
                        }
                    }
                }

                // Assets to create
                // ----------------
                ImGui::TableSetColumnIndex(2);
                itemTable("ASSETS TO CREATE", {ImGui::GetContentRegionAvail().x, tableSizeOuter.y / 2.0f}, true,
                          searchedStringRight, selectedIDsRight, firstSelectedRowRight, lastSelectedRowRight,
                          shiftSelectionRunningRight);

                // Settings section
                // ----------------
                ImGui::Spacing();
                ImGui::Indent();

                if (ImGui::BeginChild("Settings", {
                                          ImGui::GetContentRegionAvail().x,
                                          (tableSizeOuter.y / 2.0f) - ImGui::GetStyle().ItemSpacing.y * 2.0f
                                      }))
                {
                    if (selectedIDsRight.contains(-1))
                    {
                        if (UI::PropertyGridHeader("Static Mesh Settings:"))
                        {
                            UI::BeginPropertyGrid();
                            UI::Property("Generate Colliders", doGenerateStaticMeshColliders);
                            UI::EndPropertyGrid();
                            ImGui::TreePop();
                        }
                    }

                    if (selectedIDsRight.contains(-2))
                    {
                        if (UI::PropertyGridHeader("Dynamic Mesh Settings:"))
                        {
                            UI::BeginPropertyGrid();
                            UI::Property("Generate Colliders", doGenerateDynamciMeshColliders);
                            UI::EndPropertyGrid();
                            ImGui::TreePop();
                        }
                    }

                    if (selectedIDsRight.contains(-3))
                    {
                        if (UI::PropertyGridHeader("Skeleton Settings:"))
                        {
                            UI::BeginPropertyGrid();

                            // There currently are no specific settings required for creation of skeleton assets.

                            UI::EndPropertyGrid();
                            ImGui::TreePop();
                        }
                    }

                    if (selectedIDsRight.contains(-4))
                    {
                        if (UI::PropertyGridHeader("Animation Graph Settings:"))
                        {
                            UI::BeginPropertyGrid();

                            // There currently are no specific settings required for creation of the default animation graph.

                            UI::EndPropertyGrid();
                            ImGui::TreePop();
                        }
                    }

                    bool gotAnimation = false;
                    AssetHandle skeletonAssetHandle = 0;
                    bool rootMotionMask = false;
                    int32_t rootBone = 0;
                    bool rootBonesAllSame = true;
                    glm::bvec3 rootRotationMask(false);
                    glm::bvec3 rootTranslationMask(false);
                    std::string_view animationName;
                    bool rootMotionDiscard = false;

                    for (auto selectedID : selectedIDsRight)
                    {
                        if (selectedID >= 0)
                        {
                            animationName = animationNames[selectedID];

                            if (!m_CreateNewMeshPopupData.MeshToCreate->HasSkeleton())
                            {
                                skeletonAssetHandle = skeletonAssets[selectedID];
                            }

                            rootMotionMask = rootMotionMasks[selectedID];
                            rootBone = rootBones[selectedID];
                            rootRotationMask = rootRotationMasks[selectedID];
                            rootTranslationMask = rootTranslationMasks[selectedID];
                            rootMotionDiscard = rootMotionDiscards[selectedID];
                            gotAnimation = true;
                            break;
                        }
                    }

                    if (gotAnimation)
                    {
                        bool animationNameAllSame = true;
                        bool rootTranslationMaskAllSame = true;
                        bool rootMotionDiscardAllSame = true;
                        int rootMotionChosenOption = 0;
                        bool rootRotationMaskAllSame = true;
                        bool rootMotionMaskAllSame = true;
                        bool skeletonAssetHandleAllSame = true;
                        // go through the animations again to see if they have same properties
                        for (auto selectedID : selectedIDsRight)
                        {
                            if (selectedID >= 0)
                            {
                                if (animationName != animationNames[selectedID])
                                {
                                    animationNameAllSame = false;
                                }

                                if (!m_CreateNewMeshPopupData.MeshToCreate->HasSkeleton())
                                {
                                    if (skeletonAssetHandle != skeletonAssets[selectedID])
                                    {
                                        skeletonAssetHandleAllSame = false;
                                    }
                                }

                                if (rootMotionMask != rootMotionMasks[selectedID])
                                {
                                    rootMotionMaskAllSame = false;
                                }

                                if (rootBone != rootBones[selectedID])
                                {
                                    rootBonesAllSame = false;
                                }

                                if (rootRotationMask != rootRotationMasks[selectedID])
                                {
                                    rootRotationMaskAllSame = false;
                                }

                                if (rootTranslationMask != rootTranslationMasks[selectedID])
                                {
                                    rootTranslationMaskAllSame = false;
                                }

                                if (rootMotionDiscard != rootMotionDiscards[selectedID])
                                {
                                    rootMotionDiscardAllSame = false;
                                }
                            }
                        }

                        if (UI::PropertyGridHeader(std::format("Animation Settings: {}",
                                                               animationNameAllSame
                                                                   ? animationName
                                                                   : "multiple selection")))
                        {
                            UI::BeginPropertyGrid();

                            if (!m_CreateNewMeshPopupData.MeshToCreate->HasSkeleton())
                            {
                                UI::PropertyAssetReferenceSettings settings;
                                if (!skeletonOK)
                                {
                                    settings.ButtonLabelColor =
                                        ImGui::ColorConvertU32ToFloat4(Colors::Theme::textError);
                                }
                                UI::PropertyAssetReferenceError error;
                                ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, !skeletonAssetHandleAllSame);
                                if (UI::PropertyAssetReference<SkeletonAsset>(
                                    "Skeleton", skeletonAssetHandle, "", &error, settings))
                                {
                                    for (auto selectedID : selectedIDsRight)
                                    {
                                        skeletonAssets[selectedID] = skeletonAssetHandle;
                                    }
                                }
                                ImGui::PopItemFlag();
                            }

                            ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, !rootMotionMaskAllSame);
                            if(UI::Property("Extract Motion", rootMotionMask, "If left unticked, the asset will be imported as-is, and without a root motion track.  If ticked, motion will be extracted per the following settings."))
                            {
                                for (auto selectedID : selectedIDsRight)
                                {
                                    rootMotionMasks[selectedID] = rootMotionMask;
                                }
                            }
                            ImGui::PopItemFlag();

                            {
                                UI::ScopedDisable disable(!rootMotionMask || !rootMotionMaskAllSame);

                                std::vector<std::string> bones;
                                if (auto skeleton = m_CreateNewMeshPopupData.MeshToCreate->GetSkeleton(); skeleton)
                                {
                                    bones = skeleton->GetBoneNames();
                                }
                                else
                                {
                                    if (skeletonAssetHandle != 0)
                                    {
                                        if (auto skeletonAsset = AssetManager::GetAsset<SkeletonAsset>(skeletonAssetHandle); skeletonAsset)
                                        {
                                            bones = skeletonAsset->GetSkeleton().GetBoneNames();
                                        }
                                    }
                                }
                                ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, !rootBonesAllSame);
                                if (UI::PropertyDropdown("From Bone", bones, (int32_t)bones.size(), &rootBone, "Which bone will motion be extracted from."))
                                {
                                    for (auto selectedID : selectedIDsRight)
                                    {
                                        rootBones[selectedID] = rootBone;
                                    }
                                }
                                ImGui::PopItemFlag();
                                
                                ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, !rootTranslationMaskAllSame);
                                if(UI::Property("Root Translation Mask", rootTranslationMask, "These components of the selected bone's translation (in model-space) will be extracted."))
                                {
                                    for (auto selectedID : selectedIDsRight)
                                    {
                                        rootTranslationMasks[selectedID] = rootTranslationMask;
                                    }
                                }
                                ImGui::PopItemFlag();

                                ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, !rootRotationMaskAllSame);
                                if(UI::Property("Root Rotation Mask", rootRotationMask, "These components of the selected bone's rotation (in model-space) will be extracted."))
                                {
                                    for (auto selectedID : selectedIDsRight)
                                    {
                                        rootRotationMasks[selectedID] = rootRotationMask;
                                    }
                                }
                                ImGui::PopItemFlag();

                                std::map<int, const std::string_view> options = { {0, "Use as root motion"}, {1, "Discard (animation will play in-place)"} };
                                std::map<int, const std::string_view> optionsHelp = { {0, "The extracted motion will be used as the asset's root motion track."}, {1, "The extracted motion will be discarded.  This is useful to convert assets where the root bone moves to play 'in-place'."} };
                                rootMotionChosenOption = rootMotionDiscard ? 1 : 0;
                                if (UI::PropertyRadio("", rootMotionChosenOption, options, "", optionsHelp))
                                {
                                    rootMotionDiscard = rootMotionChosenOption == 1;
                                    for (auto selectedID : selectedIDsRight)
                                    {
                                        rootMotionDiscards[selectedID] = rootMotionDiscard;
                                    }
                                }
                            }

                            UI::EndPropertyGrid();
                            ImGui::TreePop();
                        }
                    }

                    ImGui::EndChild();
                }

                ImGui::EndTable();
            }
            ImGui::Spacing();

            // Create / Cancel buttons
            // -----------------------
            ImGui::BeginHorizontal("##actions", {ImGui::GetContentRegionAvail().x, 0});
            ImGui::Spring();
            {
                UI::ScopedFont largeFont(ImGui::GetIO().Fonts->Fonts[1]);

                bool isError = !overwriteExistingFiles && (!isStaticMeshPathOK || !isDynamicMeshPathOK || !
                    isSkeletonPathOK || !isAnimationGraphPathOK);
                for (size_t i = 0; !isError && (i < animationNames.size()); ++i)
                {
                    isError = isError || (!overwriteExistingFiles && !isAnimationPathOK[i]) || !isAnimationSkeletonOK[
                        i];
                }

                bool isSomethingToImport = doImportStaticMesh || doImportDynamicMesh || doImportSkeleton ||
                    doCreateAnimationGraph;
                for (size_t i = 0; i < animationNames.size(); ++i)
                {
                    isSomethingToImport = isSomethingToImport || doImportAnimations[i];
                }

                {
                    UI::ScopedDisable disable(!isSomethingToImport || isError);

                    if (ImGui::Button("Create") && isSomethingToImport && !isError)
                    {
                        SelectionManager::DeselectAll(SelectionContext::Scene);
                        Entity entity;

                        if (doImportStaticMesh)
                        {
                            AL_CORE_ASSERT(!m_CreateNewMeshPopupData.MeshToCreate->GetSubmeshes().empty());
                            // should not be possible to have doImportStaticMesh = true if there are no submeshes in the mesh source

                            std::string serializePath = m_CreateNewMeshPopupData.CreateStaticMeshFilenameBuffer.data();
                            std::filesystem::path path = Library::GetActive()->GetAssetDirectory() / makeAssetPath(-1) /
                                serializePath;
                            if (!FileSystem::Exists(path.parent_path()))
                            {
                                FileSystem::CreateDirectory(path.parent_path());
                            }

                            Ref<StaticMesh> mesh = Library::GetEditorAssetManager()->CreateNewAsset<StaticMesh>(
                                path.filename().string(), path.parent_path().string(),
                                m_CreateNewMeshPopupData.MeshToCreate->Handle, doGenerateStaticMeshColliders);

                            entity = m_CreateNewMeshPopupData.TargetEntity;
                            if (entity)
                            {
                                if (!entity.HasComponent<StaticMeshComponent>())
                                    entity.AddComponent<StaticMeshComponent>();

                                StaticMeshComponent& mc = entity.GetComponent<StaticMeshComponent>();
                                mc.StaticMesh = mesh->Handle;
                            }
                            else
                            {
                                entity = m_EditorScene->InstantiateStaticMesh(mesh);
                                SelectionManager::Select(SelectionContext::Scene, entity.GetUUID());
                            }
                        }

                        if (doImportDynamicMesh)
                        {
                            AL_CORE_ASSERT(!m_CreateNewMeshPopupData.MeshToCreate->GetSubmeshes().empty());
                            // should not be possible to have doImportDynamicMesh = true if there are no submeshes in the mesh source
                            std::string serializePath = m_CreateNewMeshPopupData.CreateDynamicMeshFilenameBuffer.data();
                            std::filesystem::path path = Library::GetActive()->GetAssetDirectory() / makeAssetPath(-2) /
                                serializePath;
                            if (!FileSystem::Exists(path.parent_path()))
                            {
                                FileSystem::CreateDirectory(path.parent_path());
                            }

                            Ref<Mesh> mesh = Library::GetEditorAssetManager()->CreateNewAsset<Mesh>(
                                path.filename().string(), path.parent_path().string(),
                                m_CreateNewMeshPopupData.MeshToCreate->Handle, doGenerateDynamciMeshColliders);

                            entity = m_CreateNewMeshPopupData.TargetEntity;
                            if (entity)
                            {
                                if (!entity.HasComponent<SubmeshComponent>())
                                    entity.AddComponent<SubmeshComponent>();

                                SubmeshComponent& mc = entity.GetComponent<SubmeshComponent>();
                                mc.Mesh = mesh->Handle;
                            }
                            else
                            {
                                entity = m_EditorScene->InstantiateMesh(mesh);
                                SelectionManager::Select(SelectionContext::Scene, entity.GetUUID());
                            }
                        }

                        Ref<SkeletonAsset> skeletonAsset;
                        if (doImportSkeleton)
                        {
                            AL_CORE_ASSERT(m_CreateNewMeshPopupData.MeshToCreate->HasSkeleton());
                            // should not be possible to have doImportSkeleton = true if the mesh source has no skeleton
                            std::string serializePath = m_CreateNewMeshPopupData.CreateSkeletonFilenameBuffer.data();
                            std::filesystem::path path = Library::GetActive()->GetAssetDirectory() / makeAssetPath(-3) /
                                serializePath;
                            if (!FileSystem::Exists(path.parent_path()))
                            {
                                FileSystem::CreateDirectory(path.parent_path());
                            }
                            skeletonAsset = Library::GetEditorAssetManager()->CreateNewAsset<SkeletonAsset>(
                                path.filename().string(), path.parent_path().string(),
                                m_CreateNewMeshPopupData.MeshToCreate->Handle);
                        }

                        std::vector<Ref<AnimationAsset>> animationAssets;
                        animationAssets.reserve(doImportAnimations.size());
                        for (size_t i = 0; i < doImportAnimations.size(); ++i)
                        {
                            if (doImportAnimations[i])
                            {
                                AL_CORE_ASSERT(animationNames.size() > i);
                                std::string serializePath = m_CreateNewMeshPopupData.CreateAnimationFilenameBuffer[i].
                                    data();
                                std::filesystem::path path = Library::GetActive()->GetAssetDirectory() /
                                    makeAssetPath(static_cast<int>(i)) / serializePath;
                                if (!FileSystem::Exists(path.parent_path()))
                                {
                                    FileSystem::CreateDirectory(path.parent_path());
                                }

                                if (m_CreateNewMeshPopupData.MeshToCreate->HasSkeleton())
                                {
                                    skeletonAssets[i] = assetData.Handle;
                                }
                                else
                                {
                                    auto skeletonAsset = AssetManager::GetAsset<SkeletonAsset>(skeletonAssets[i]);
                                    AL_CORE_ASSERT(skeletonAsset);
                                    skeletonAssets[i] = skeletonAsset->GetMeshSource();
                                }
                                glm::vec3 rootTranslationMask = {
                                    rootTranslationMasks[i].x ? 1.0f : 0.0f, rootTranslationMasks[i].y ? 1.0f : 0.0f,
                                    rootTranslationMasks[i].z ? 1.0f : 0.0f
                                };
                                glm::vec3 rootRotationMask = { rootRotationMasks[i].x ? 1.0f : 0.0f, rootRotationMasks[i].y ? 1.0f : 0.0f, rootRotationMasks[i].z ? 1.0f : 0.0f };
                                animationAssets.emplace_back(Library::GetEditorAssetManager()->CreateNewAsset<AnimationAsset>(path.filename().string(), path.parent_path().string(), assetData.Handle, skeletonAssets[i], animationNames[i], rootMotionMasks[i], rootBones[i], rootTranslationMask, rootRotationMask, rootMotionDiscards[i]));
                            }
                        }

                        if (doCreateAnimationGraph)
                        {
                            // Create new animation graph by copying the default one from Resources
                            std::string serializePath = m_CreateNewMeshPopupData.CreateGraphFilenameBuffer.data();
                            std::filesystem::path path = Library::GetActive()->GetAssetDirectory() / makeAssetPath(-4) /
                                serializePath;
                            if (!FileSystem::Exists(path.parent_path()))
                            {
                                FileSystem::CreateDirectory(path.parent_path());
                            }
                            auto animationGraphAsset = Library::GetEditorAssetManager()->CreateNewAsset<
                                AnimationGraphAsset>(path.filename().string(), path.parent_path().string());
                            AnimationGraphAssetSerializer::TryLoadData(
                                "Resources/Animation/DefaultAnimationGraph.aanimgraph", animationGraphAsset);
                            Library::GetEditorAssetManager()->ReplaceLoadedAsset(
                                animationGraphAsset->Handle, animationGraphAsset);

                            // Fill in new animation graph with the Skeleton and Animation assets created (or not) above
                            AnimationGraphNodeEditorModel model(animationGraphAsset);
                            if (skeletonAsset)
                            {
                                model.SetSkeletonHandle(skeletonAsset->Handle);
                            }
                            if (!animationAssets.empty())
                            {
                                auto animations = choc::value::createArray(
                                    static_cast<uint32_t>(animationAssets.size()), [&animationAssets](uint32_t i)
                                    {
                                        return Utils::CreateAssetHandleValue<AssetType::Animation>(
                                            animationAssets[i]->Handle);
                                    });
                                model.GetLocalVariables().Set("Animations", animations);
                            }

                            AssetImporter::Serialize(animationGraphAsset);
                            model.CompileGraph();

                            // Add animation graph to entity
                            if (entity)
                            {
                                if (!entity.HasComponent<AnimationComponent>())
                                    entity.AddComponent<AnimationComponent>();

                                auto& anim = entity.GetComponent<AnimationComponent>();
                                anim.AnimationGraphHandle = animationGraphAsset->Handle;
                                anim.AnimationGraph = animationGraphAsset->CreateInstance();
                                AL_CORE_ASSERT(anim.AnimationGraph); // this is Almond's internal animation graph for playing a simple asset. It should not fail to instantiate
                                anim.BoneEntityIds = m_CurrentScene->FindBoneEntityIds(
                                    entity, entity, anim.AnimationGraph->GetSkeleton());
                                anim.RootBoneTransform = m_CurrentScene->FindRootBoneTransform(entity, anim.BoneEntityIds);
                            }
                        }

                        m_CreateNewMeshPopupData = {};
                        dccHandle = 0;
                        ImGui::CloseCurrentPopup();
                    }
                }

                ImGui::Spacing();

                if (ImGui::Button("Cancel"))
                {
                    m_CreateNewMeshPopupData = {};
                    dccHandle = 0;
                    ImGui::CloseCurrentPopup();
                }
            }

            ImGui::Spacing();
            ImGui::EndHorizontal();
        }, 1200, 900, 400, 400, -1, -1, 0);
    }

    void LibraryLayer::UI_ShowInvalidAssetMetadataPopup()
    {
        UI::ShowMessageBox("Invalid Asset Metadata", [&]()
        {
            ImGui::TextWrapped(
                "You tried to use an asset with invalid metadata. This can happen when an asset has a reference to another non-existent asset, or when as asset is empty.");
            ImGui::Separator();

            auto& metadata = m_InvalidAssetMetadataPopupData.Metadata;
            UI::BeginPropertyGrid();
            const auto& filepath = metadata.FilePath.string();
            UI::Property("Asset Filepath", filepath);
            UI::Property("Asset ID", std::format("{0}", static_cast<uint64_t>(metadata.Handle)));
            UI::EndPropertyGrid();

            if (ImGui::Button("OK"))
                ImGui::CloseCurrentPopup();
        }, 400);
    }

    void LibraryLayer::UI_ShowNoMeshPopup()
    {
        UI::ShowMessageBox("No Mesh", []()
        {
            ImGui::TextWrapped("A mesh asset was not created because no meshes were found in the source asset.");
            if (ImGui::Button("OK"))
            {
                ImGui::CloseCurrentPopup();
            }
        }, 400);
    }

    void LibraryLayer::UI_ShowNoSkeletonPopup()
    {
        UI::ShowMessageBox("No Skeleton", []()
        {
            ImGui::TextWrapped(
                "A skeleton asset was not created because no skeletal animation rig was found in the source asset.  (Note: if the source asset does contain a skeleton but is unskinned (i.e. no mesh), then Assimp will not load that skeleton).");
            if (ImGui::Button("OK"))
            {
                ImGui::CloseCurrentPopup();
            }
        }, 400);
    }

    void LibraryLayer::UI_ShowNoAnimationPopup()
    {
        UI::ShowMessageBox("No Animation", []()
        {
            ImGui::TextWrapped(
                "An animation asset was not created because no animations were found in the source asset.");
            if (ImGui::Button("OK"))
            {
                ImGui::CloseCurrentPopup();
            }
        }, 400);
    }

    void LibraryLayer::UI_ShowNewScenePopup()
    {
        static char s_NewSceneName[128];

        UI::ShowMessageBox("New Scene", [this]()
        {
            ImGui::BeginVertical("NewSceneVertical");
            ImGui::InputTextWithHint("##scene_name_input", "Name", s_NewSceneName, 128);

            ImGui::BeginHorizontal("NewSceneHorizontal");
            if (ImGui::Button("Create"))
            {
                NewScene(s_NewSceneName);
                ImGui::CloseCurrentPopup();
            }

            if (ImGui::Button("Cancel"))
                ImGui::CloseCurrentPopup();

            ImGui::EndHorizontal();
            ImGui::EndVertical();
        }, 400);
    }

    void LibraryLayer::UI_StatisticsPanel()
    {
        if (!m_ShowStatisticsPanel)
            return;

        if (ImGui::Begin("Statistics"))
        {
            ImGui::PushStyleColor(ImGuiCol_WindowBg, Colors::Theme::backgroundDark);
            ImGui::PushStyleColor(ImGuiCol_ChildBg, Colors::Theme::backgroundDark);

            ImGuiTabBarFlags tab_bar_flags = ImGuiTabBarFlags_None;
            if (ImGui::BeginTabBar("StatisticsTabs", tab_bar_flags))
            {
                Application& app = Application::Get();

                if (ImGui::BeginTabItem("Renderer"))
                {
                    auto& caps = Renderer::GetCapabilities();
                    ImGui::Text("Vendor: %s", caps.Vendor.c_str());
                    ImGui::Text("Renderer: %s", caps.Device.c_str());
                    ImGui::Text("Version: %s", caps.Version.c_str());
                    ImGui::Separator();
                    ImGui::Text("Frame Time: %.2fms\n", app.GetTimestep().GetMilliseconds());

#if 0
					if (RendererAPI::Current() == RendererAPIType::Vulkan)
					{
						GPUMemoryStats memoryStats = VulkanAllocator::GetStats();
						std::string used = Utils::BytesToString(memoryStats.Used);
						std::string free = Utils::BytesToString(memoryStats.Free);
						ImGui::Text("Used VRAM: %s", used.c_str());
						ImGui::Text("Free VRAM: %s", free.c_str());
						ImGui::Text("Descriptor Allocs: %d", VulkanRenderer::GetDescriptorAllocationCount(Renderer::RT_GetCurrentFrameIndex()));
					}
#endif
                    ImGui::Separator();
                    {
                        UI::ScopedFont boldFont(ImGui::GetIO().Fonts->Fonts[0]);
                        ImGui::Text("Resource Allocations");
                    }
                    {
                        const auto& renderResourceAllocationCounts = RendererUtils::GetResourceAllocationCounts();
                        ImGui::Text("Samplers: %d", renderResourceAllocationCounts.Samplers);
                    }
                    ImGui::Separator();
                    bool vsync = app.GetWindow().IsVSync();
                    if (UI::Checkbox("##Vsync", &vsync))
                        app.GetWindow().SetVSync(vsync);
                    ImGui::SameLine();
                    ImGui::TextUnformatted("Vsync");

                    ImGui::Separator();
                    ImGui::Separator();

                    {
                        {
                            UI::ScopedFont boldFont(ImGui::GetIO().Fonts->Fonts[0]);
                            ImGui::Text("Renderer2D (per-frame)");
                        }
                        const auto& drawStats = m_ViewportRenderer->GetRenderer2D()->GetDrawStats();
                        const auto& memoryStats = m_ViewportRenderer->GetRenderer2D()->GetMemoryStats();
                        const auto& spec = m_ViewportRenderer->GetRenderer2D()->GetSpecification();

                        std::string memoryUsedStr = Utils::BytesToString(memoryStats.Used);
                        std::string memoryAllocatedPerFrameStr = Utils::BytesToString(
                            memoryStats.GetAllocatedPerFrame());
                        std::string memoryAllocatedTotalStr = Utils::BytesToString(memoryStats.TotalAllocated);

                        ImGui::Text("Draw Calls: %d", drawStats.DrawCalls);
                        ImGui::Text("Quads: %d", drawStats.QuadCount);
                        ImGui::Text("Lines: %d", drawStats.LineCount);
                        ImGui::Separator();
                        ImGui::Text("Max Quads: %d", spec.MaxQuads);
                        ImGui::Text("Max Lines: %d", spec.MaxLines);
                        ImGui::Text("Memory Used: %s", memoryUsedStr.c_str());
                        ImGui::Text("Memory Allocated (per-frame): %s", memoryAllocatedPerFrameStr.c_str());
                        ImGui::Text("Memory Allocated (total): %s", memoryAllocatedTotalStr.c_str());
                    }

                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("Audio"))
                {
                    ImGui::Separator();
                    Audio::Stats audioStats = MiniAudioEngine::GetStats();
                    std::string objects = std::to_string(audioStats.AudioObjects);
                    std::string events = std::to_string(audioStats.ActiveEvents);
                    std::string active = std::to_string(audioStats.NumActiveSounds);
                    std::string max = std::to_string(audioStats.TotalSources);
                    std::string ramEn = Utils::BytesToString(audioStats.MemEngine);
                    std::string ramRM = Utils::BytesToString(audioStats.MemResManager);
                    ImGui::Text("Audio Objects: %s", objects.c_str());
                    ImGui::Text("Active Events: %s", events.c_str());
                    ImGui::Text("Active Sources: %s", active.c_str());
                    ImGui::Text("Max Sources: %s", max.c_str());
                    ImGui::Separator();
                    ImGui::Text("Frame Time: %.3fms\n", audioStats.FrameTime);
                    ImGui::Text("Used RAM (Engine - backend): %s", ramEn.c_str());
                    ImGui::Text("Used RAM (Resource Manager): %s", ramRM.c_str());
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("Performance"))
                {
                    ImGui::Text("Frame Time: %.2fms\n", app.GetTimestep().GetMilliseconds());
                    ImGui::Text("AssetUpdate took: %.3fms\n", m_AssetUpdatePerf);
                    ImGui::Text("(%d loaded assets)\n", static_cast<int>(AssetManager::GetLoadedAssets().size()));
                    const auto& prevFrameData = app.GetProfilerPreviousFrameData();

                    for (const auto& [name, perFrameData] : prevFrameData)
                    {
                        ImGui::Text("%.3fms [%d] - %s\n", perFrameData.Time, perFrameData.Samples, name);
                    }
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("Memory"))
                {
#if AL_TRACK_MEMORY
                    const auto& allocStats = Memory::GetAllocationStats();
                    const auto& allocStatsMap = Allocator::GetAllocationStats();

                    {
                        std::string totalAllocatedStr = Utils::BytesToString(allocStats.TotalAllocated);
                        std::string totalFreedStr = Utils::BytesToString(allocStats.TotalFreed);
                        std::string totalUsedStr = Utils::BytesToString(
                            allocStats.TotalAllocated - allocStats.TotalFreed);

                        ImGui::Text("Total allocated %s", totalAllocatedStr.c_str());
                        ImGui::Text("Total freed %s", totalFreedStr.c_str());
                        ImGui::Text("Current usage: %s", totalUsedStr.c_str());
                    }

                    ImGui::Separator();

                    static std::string searchedString;
                    UI::Widgets::SearchWidget(searchedString);


                    struct MemoryRefEntry
                    {
                        const char* Category;
                        size_t Size;
                    };
                    std::vector<MemoryRefEntry> sortedEntries;
                    sortedEntries.reserve(allocStatsMap.size());
                    for (auto& [category, stats] : allocStatsMap)
                    {
                        if (!UI::IsMatchingSearch(category, searchedString))
                            continue;

                        sortedEntries.push_back({category, stats.TotalAllocated - stats.TotalFreed});
                    }

                    std::ranges::sort(sortedEntries, [](auto& a, auto& b) { return a.Size > b.Size; });

                    for (const auto& entry : sortedEntries)
                    {
                        std::string usageStr = Utils::BytesToString(entry.Size);

                        if (const char* slash = strstr(entry.Category, "\\"))
                        {
                            std::string tag = slash;
                            auto lastSlash = tag.find_last_of("\\");
                            if (lastSlash != std::string::npos)
                                tag = tag.substr(lastSlash + 1, tag.size() - lastSlash);

                            ImGui::TextColored(ImVec4(0.3f, 0.4f, 0.9f, 1.0f), "%s: %s", tag.c_str(), usageStr.c_str());
                        }
                        else
                        {
                            const char* category = entry.Category;
                            if (category = strstr(entry.Category, "class"))
                                category += 6;
                            ImGui::Text("%s: %s", category, usageStr.c_str());
                        }
                    }
#else
					ImGui::TextColored(ImVec4(0.9f, 0.35f, 0.3f, 1.0f), "Memory is not being tracked because AL_TRACK_MEMORY is not defined!");
#endif

                    ImGui::EndTabItem();
                }
                ImGui::EndTabBar();
            }

            ImGui::PopStyleColor(2);
        }

        ImGui::End();
    }

    void LibraryLayer::OnCreateMeshFromMeshSource(const Entity& entity, const Ref<MeshSource>& meshSource)
    {
        m_CreateNewMeshPopupData.MeshToCreate = meshSource;
        m_CreateNewMeshPopupData.TargetEntity = entity;
        UI_ShowCreateAssetsFromMeshSourcePopup();
    }

    void LibraryLayer::SceneHierarchyInvalidMetadataCallback(Entity entity, const AssetHandle& handle)
    {
        m_InvalidAssetMetadataPopupData.Metadata = Library::GetEditorAssetManager()->GetMetadata(handle);
        UI_ShowInvalidAssetMetadataPopup();
    }

    void LibraryLayer::SceneHierarchySetEditorCameraTransform(Entity entity)
    {
        TransformComponent& tc = entity.Transform();
        tc.SetTransform(glm::inverse(m_EditorCamera.GetViewMatrix()));
    }

    void LibraryLayer::OnImGuiRender()
    {
        AL_PROFILE_FUNC();

        // ImGui::ShowDemoWindow();

        // ImGui + Dockspace Setup ------------------------------------------------------------------------------
        ImGuiIO& io = ImGui::GetIO();
        ImGuiStyle& style = ImGui::GetStyle();
        auto boldFont = io.Fonts->Fonts[0];
        auto largeFont = io.Fonts->Fonts[1];

        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || (ImGui::IsMouseClicked(ImGuiMouseButton_Right) && !
            m_StartedCameraClickInViewport))
        {
            if (m_SceneState != SceneState::Play)
            {
                ImGui::FocusWindow(GImGui->HoveredWindow);
                Input::SetCursorMode(CursorMode::Normal);
            }
        }

        io.ConfigWindowsResizeFromEdges = io.BackendFlags & ImGuiBackendFlags_HasMouseCursors;

        // We are using the ImGuiWindowFlags_NoDocking flag to make the parent window not dockable into,
        // because it would be confusing to have two docking targets within each others.
        ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoDocking;

        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->Pos);
        ImGui::SetNextWindowSize(viewport->Size);
        ImGui::SetNextWindowViewport(viewport->ID);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove;
        window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

        auto* window = static_cast<GLFWwindow*>(Application::Get().GetWindow().GetNativeWindow());
        bool isMaximized = static_cast<bool>(glfwGetWindowAttrib(window, GLFW_MAXIMIZED));

#ifdef AL_PLATFORM_WINDOWS
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, isMaximized ? ImVec2(6.0f, 6.0f) : ImVec2(1.0f, 1.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 3.0f);
#else
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
#endif

        ImGui::PushStyleColor(ImGuiCol_MenuBarBg, ImVec4{0.0f, 0.0f, 0.0f, 0.0f});
        ImGui::Begin("DockSpace Demo", nullptr, window_flags);
        ImGui::PopStyleColor(); // MenuBarBg
        ImGui::PopStyleVar(2);

        ImGui::PopStyleVar(2);

        {
            UI::ScopedColor windowBorder(ImGuiCol_Border, IM_COL32(50, 50, 50, 255));
            // Draw window border if the window is not maximized
            if (!isMaximized)
                UI::RenderWindowOuterBorders(ImGui::GetCurrentWindow());
        }
        UI_HandleManualWindowResize();

        const float titlebarHeight = UI_DrawTitlebar();
        ImGui::SetCursorPosY(titlebarHeight + ImGui::GetCurrentWindow()->WindowPadding.y);

        // Dockspace
        float minWinSizeX = style.WindowMinSize.x;
        style.WindowMinSize.x = 370.0f;
        ImGui::DockSpace(ImGui::GetID("MyDockspace"));
        style.WindowMinSize.x = minWinSizeX;

        // Editor Panel ------------------------------------------------------------------------------
        //ImGui::ShowDemoWindow();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::Begin("Viewport");
        {
            m_ViewportPanelMouseOver = ImGui::IsWindowHovered();
            if (m_EditorCameraInRuntime)
                m_ViewportPanelMouseOver = true;
            m_ViewportPanelFocused = ImGui::IsWindowFocused();

            Application::Get().GetImGuiLayer()->AllowInputEvents(
                !(m_ViewportPanelMouseOver && Input::IsMouseButtonDown(MouseButton::Right)));

            auto minBound = ImGui::GetWindowPos();
            auto windowSize = ImGui::GetWindowSize();
            ImVec2 maxBound = { minBound.x + windowSize.x, minBound.y + windowSize.y };

            auto viewportOffset = ImGui::GetCursorPos(); // includes tab bar
            minBound.x += viewportOffset.x;
            minBound.y += viewportOffset.y;
            
            m_ViewportBounds[0] = {minBound.x, minBound.y};
            m_ViewportBounds[1] = {maxBound.x, maxBound.y};

            ImVec2 viewportSize = { maxBound.x - minBound.x, maxBound.y - minBound.y };
            if ((viewportSize.x > 0.0f) && (viewportSize.y > 0.0f))
            {
                m_ViewportRenderer->SetViewportSize(static_cast<uint32_t>(viewportSize.x), static_cast<uint32_t>(viewportSize.y));
                m_EditorScene->SetViewportBounds(static_cast<uint32_t>(minBound.x), static_cast<uint32_t>(minBound.y), static_cast<uint32_t>(maxBound.x), static_cast<uint32_t>(maxBound.y));
                if (m_RuntimeScene)
                {
                    m_RuntimeScene->SetViewportBounds(static_cast<uint32_t>(minBound.x), static_cast<uint32_t>(minBound.y), static_cast<uint32_t>(maxBound.x), static_cast<uint32_t>(maxBound.y));
                }
                m_EditorCamera.SetViewportBounds(static_cast<uint32_t>(minBound.x), static_cast<uint32_t>(minBound.y), static_cast<uint32_t>(maxBound.x), static_cast<uint32_t>(maxBound.y));

                // Render viewport image
                UI::Image(m_ViewportRenderer->GetFinalPassImage(), viewportSize, { 0, 1 }, { 1, 0 });

                m_AllowViewportCameraEvents = (ImGui::IsMouseHoveringRect(minBound, maxBound) && m_ViewportPanelFocused) || m_StartedCameraClickInViewport;

                UI_GizmosToolbar();
                UI_CentralToolbar();
                UI_ViewportSettings();

                if (m_ShowGizmos && (m_ShowGizmosInPlayMode || m_CurrentScene != m_RuntimeScene))
                    UI_DrawGizmos();

                UI_HandleAssetDrop();
            }
        }
        ImGui::End();
        ImGui::PopStyleVar();

#if CameraDebug
		ImGui::Begin("Camera Debug");
        ImGui::Text(std::format("Distance: {}", m_EditorCamera.m_Distance).c_str());
        ImGui::Text(std::format("Focal Point: {}, {}, {}", m_EditorCamera.m_FocalPoint.x, m_EditorCamera.m_FocalPoint.y, m_EditorCamera.m_FocalPoint.z).c_str());
        ImGui::Text(std::format("Rotation: {}, {}, {}", m_EditorCamera.m_WorldRotation.x, m_EditorCamera.m_WorldRotation.y, m_EditorCamera.m_WorldRotation.z).c_str());
        ImGui::Text(std::format("Up Dir: {}, {}, {}", m_EditorCamera.GetUpDirection().x, m_EditorCamera.GetUpDirection().y, m_EditorCamera.GetUpDirection().z).c_str());
        ImGui::Text(std::format("Strafe Dir: {}, {}, {}", m_EditorCamera.GetRightDirection().x, m_EditorCamera.GetRightDirection().y, m_EditorCamera.GetRightDirection().z).c_str());
        ImGui::Text(std::format("Yaw: {}", m_EditorCamera.m_Yaw).c_str());
        ImGui::Text(std::format("Yaw Delta: {}", m_EditorCamera.m_YawDelta).c_str());
        ImGui::Text(std::format("Pitch: {}", m_EditorCamera.m_Pitch).c_str());
        ImGui::Text(std::format("Pitch Delta: {}", m_EditorCamera.m_PitchDelta).c_str());
        ImGui::Text(std::format("Position: ({}, {}, {})", m_EditorCamera.m_Position.x, m_EditorCamera.m_Position.y, m_EditorCamera.m_Position.z).c_str());
        ImGui::Text(std::format("Position Delta: ({}, {}, {})", m_EditorCamera.m_PositionDelta.x, m_EditorCamera.m_PositionDelta.y, m_EditorCamera.m_PositionDelta.z).c_str());
        ImGui::Text(std::format("View matrix: [{}, {}, {}, {}]", m_EditorCamera.m_ViewMatrix[0].x, m_EditorCamera.m_ViewMatrix[0].y, m_EditorCamera.m_ViewMatrix[0].z, m_EditorCamera.m_ViewMatrix[0].w).c_str());
        ImGui::Text(std::format("		      [{}, {}, {}, {}]", m_EditorCamera.m_ViewMatrix[1].x, m_EditorCamera.m_ViewMatrix[1].y, m_EditorCamera.m_ViewMatrix[1].z, m_EditorCamera.m_ViewMatrix[1].w).c_str());
        ImGui::Text(std::format("		      [{}, {}, {}, {}]", m_EditorCamera.m_ViewMatrix[2].x, m_EditorCamera.m_ViewMatrix[2].y, m_EditorCamera.m_ViewMatrix[2].z, m_EditorCamera.m_ViewMatrix[2].w).c_str());
        ImGui::Text(std::format("		      [{}, {}, {}, {}]", m_EditorCamera.m_ViewMatrix[3].x, m_EditorCamera.m_ViewMatrix[3].y, m_EditorCamera.m_ViewMatrix[3].z, m_EditorCamera.m_ViewMatrix[3].w).c_str());
        ImGui::End();
#endif

        if (m_ShowSecondViewport)
        {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            ImGui::Begin("Second Viewport");

            m_ViewportPanel2MouseOver = ImGui::IsWindowHovered();
            m_ViewportPanel2Focused = ImGui::IsWindowFocused();

            auto windowSize = ImGui::GetWindowSize();
            ImVec2 minBound = ImGui::GetWindowPos();
            ImVec2 maxBound = { minBound.x + windowSize.x, minBound.y + windowSize.y };
            
            auto viewportOffset = ImGui::GetCursorPos(); // includes tab bar
            
            minBound.x += viewportOffset.x;
            minBound.y += viewportOffset.y;

            ImVec2 viewportSize = { maxBound.x - minBound.x, maxBound.y - minBound.y };
            
            if (viewportSize.x > 1 && viewportSize.y > 1)
            {
                m_SecondViewportRenderer->SetViewportSize(static_cast<uint32_t>(viewportSize.x), static_cast<uint32_t>(viewportSize.y));
                m_SecondEditorCamera.SetViewportBounds(static_cast<uint32_t>(minBound.x), static_cast<uint32_t>(minBound.y), static_cast<uint32_t>(maxBound.x), static_cast<uint32_t>(maxBound.y));

                // Render viewport image
                UI::Image(m_SecondViewportRenderer->GetFinalPassImage(), viewportSize, {0, 1}, {1, 0});
                
                m_SecondViewportBounds[0] = {minBound.x, minBound.y};
                m_SecondViewportBounds[1] = {maxBound.x, maxBound.y};

                if (m_ViewportPanel2MouseOver)
                    UI_DrawGizmos();

                UI_HandleAssetDrop();
            }
            ImGui::End();
            ImGui::PopStyleVar();
        }
        else
        {
            m_ViewportPanel2MouseOver = false;
        }

        m_PanelManager->OnImGuiRender();

        if (m_ViewportPanelFocused)
            m_FocusedRenderer = m_ViewportRenderer;
        else if (m_ViewportPanel2Focused)
            m_FocusedRenderer = m_SecondViewportRenderer;

        if (m_ShowMetricsTool)
            ImGui::ShowMetricsWindow(&m_ShowMetricsTool);

        if (m_ShowStackTool)
            ImGui::ShowStackToolWindow(&m_ShowStackTool);

        if (m_ShowStyleEditor)
        {
            ImGui::Begin("ImGui Style Editor", &m_ShowStyleEditor);
            ImGui::ShowStyleEditor();
            ImGui::End();
        }

        ImGui::End();

        UI_StatisticsPanel();
        UI_BuildAssetPackDialog();

        UI::RenderMessageBoxes();

        AssetEditorPanel::OnImGuiRender();

        if (strlen(s_OpenLibraryFilePathBuffer) > 0)
        {
            OpenLibrary(s_OpenLibraryFilePathBuffer);
        }

        m_TreeContentBrowserPanel.OnImGuiRender(m_EditorCamera);
    }

    void LibraryLayer::OnEvent(Event& e)
    {
        AssetEditorPanel::OnEvent(e);
        m_PanelManager->OnEvent(e);

        if (m_SceneState == SceneState::Edit)
        {
            if (m_AllowViewportCameraEvents)
                m_EditorCamera.OnEvent(e);

            if (m_ViewportPanel2MouseOver)
                m_SecondEditorCamera.OnEvent(e);
        }
        else if (m_SceneState == SceneState::Simulate)
        {
            if (m_AllowViewportCameraEvents)
                m_EditorCamera.OnEvent(e);
        }

        m_CurrentScene->OnEvent(e);

        EventDispatcher dispatcher(e);
        dispatcher.Dispatch<KeyPressedEvent>([this](const KeyPressedEvent& event) { return OnKeyPressed(event); });
        dispatcher.Dispatch<MouseButtonPressedEvent>([this](const MouseButtonPressedEvent& event)
        {
            return OnMouseButtonPressed(event);
        });
        dispatcher.Dispatch<WindowTitleBarHitTestEvent>([this](const WindowTitleBarHitTestEvent& event)
        {
            event.SetHit(UI_TitleBarHitTest(event.GetX(), event.GetY()));
            return true;
        });
        dispatcher.Dispatch<WindowCloseEvent>([this](WindowCloseEvent& event)
        {
            if ((m_SceneState == SceneState::Play) || (m_SceneState == SceneState::Pause))
                OnSceneStop();
            else if (m_SceneState == SceneState::Simulate)
                OnSceneStopSimulation();

            return false; // give other things a chance to react to window close
        });

        dispatcher.Dispatch<EditorExitPlayModeEvent>([this](EditorExitPlayModeEvent& event)
        {
            if ((m_SceneState == SceneState::Play) || (m_SceneState == SceneState::Pause))
                OnSceneStop();
            return true;
        });

        dispatcher.Dispatch<AssetReloadedEvent>([this](const AssetReloadedEvent& event)
        {
            if (m_EditorScene) m_EditorScene->OnAssetReloaded(event.AssetHandle);
            if (m_RuntimeScene) m_RuntimeScene->OnAssetReloaded(event.AssetHandle);
            if (m_SimulationScene) m_SimulationScene->OnAssetReloaded(event.AssetHandle);
            return false;
        });
    }

    bool LibraryLayer::OnKeyPressed(const KeyPressedEvent& e)
    {
        if (UI::IsWindowFocused("Viewport") || UI::IsWindowFocused("Scene Hierarchy"))
        {
            if ((m_ViewportPanelMouseOver || m_ViewportPanel2MouseOver) && !Input::IsMouseButtonDown(MouseButton::Right)
                && m_CurrentScene != m_RuntimeScene)
            {
                switch (e.GetKeyCode())
                {
                case KeyCode::Q:
                    m_GizmoType = -1;
                    break;
                case KeyCode::W:
                    m_GizmoType = ImGuizmo::OPERATION::TRANSLATE;
                    break;
                case KeyCode::E:
                    m_GizmoType = ImGuizmo::OPERATION::ROTATE;
                    break;
                case KeyCode::R:
                    m_GizmoType = ImGuizmo::OPERATION::SCALE;
                    break;
                case KeyCode::F:
                    {
                        if (SelectionManager::GetSelectionCount(SelectionContext::Scene) == 0)
                            break;

                        // TODO(Peter): Maybe compute average location to focus on? Or maybe cycle through all the selected entities?
                        UUID selectedEntityID = SelectionManager::GetSelections(SelectionContext::Scene).front();
                        Entity selectedEntity = m_CurrentScene->GetEntityWithUUID(selectedEntityID);
                        m_EditorCamera.Focus(m_CurrentScene->GetWorldSpaceTransform(selectedEntity).Translation);
                        break;
                    }
                }
            }

            switch (e.GetKeyCode())
            {
            case KeyCode::Escape:
                SelectionManager::DeselectAll();
                break;
            case KeyCode::P:
                {
                    if (Input::IsKeyDown(KeyCode::LeftAlt))
                    {
                        if (m_SceneState == SceneState::Play)
                            OnSceneStop();
                        else
                            OnScenePlay();
                    }
                    break;
                }
            case KeyCode::Delete:
                {
                    // NOTE(Peter): Intentional copy since DeleteEntity modifies the selection map
                    auto selectedEntities = SelectionManager::GetSelections(SelectionContext::Scene);
                    for (auto entityID : selectedEntities)
                    {
                        // Can only delete entities that are not child of (dynamic) mesh
                        auto entity = m_CurrentScene->TryGetEntityWithUUID(entityID);
                        if (!entity.HasComponent<MeshTagComponent>())
                        {
                            DeleteEntity(entity);
                        }
                    }
                    break;
                }
            }
        }

        if (Input::IsKeyDown(AL_KEY_LEFT_CONTROL) && !Input::IsMouseButtonDown(MouseButton::Right))
        {
            switch (e.GetKeyCode())
            {
            case KeyCode::B:
                // Toggle bounding boxes 
                m_ShowBoundingBoxes = !m_ShowBoundingBoxes;
                break;
            case KeyCode::D:
                {
                    auto selectedEntities = SelectionManager::GetSelections(SelectionContext::Scene);
                    for (const auto& entityID : selectedEntities)
                    {
                        Entity entity = m_CurrentScene->GetEntityWithUUID(entityID);

                        Entity duplicate = m_CurrentScene->DuplicateEntity(entity);
                        SelectionManager::Deselect(SelectionContext::Scene, entity.GetUUID());
                        SelectionManager::Select(SelectionContext::Scene, duplicate.GetUUID());
                    }
                    break;
                }
            case KeyCode::G:
                // Toggle grid
                m_ViewportRenderer->GetOptions().ShowGrid = !m_ViewportRenderer->GetOptions().ShowGrid;
                break;
            case KeyCode::P:
                {
                    auto& viewportRendererOptions = m_ViewportRenderer->GetOptions();
                    viewportRendererOptions.ShowPhysicsColliders = !viewportRendererOptions.ShowPhysicsColliders;
                    break;
                }
            case KeyCode::O:
                OpenLibrary();
                break;
            case KeyCode::S:
                SaveScene();
                break;
            }

            if (Input::IsKeyDown(AL_KEY_LEFT_SHIFT))
            {
                switch (e.GetKeyCode())
                {
                case KeyCode::S:
                    SaveSceneAs();
                    break;
                }
            }
        }

        if (m_SceneState == SceneState::Play && e.GetKeyCode() == KeyCode::Escape)
            Input::SetCursorMode(CursorMode::Normal);

        if (m_SceneState == SceneState::Play && Input::IsKeyDown(AL_KEY_LEFT_ALT))
        {
            if (e.GetRepeatCount() == 0)
            {
                switch (e.GetKeyCode())
                {
                case KeyCode::C:
                    m_EditorCameraInRuntime = !m_EditorCameraInRuntime;
                    break;
                }
            }
        }

        return false;
    }

    bool LibraryLayer::OnMouseButtonPressed(const MouseButtonPressedEvent& e)
    {
        if (m_CurrentScene == m_RuntimeScene)
            return false;

        if (e.GetMouseButton() != MouseButton::Left)
            return false;

        if (!m_ViewportPanelMouseOver && !m_ViewportPanel2MouseOver)
            return false;

        if (Input::IsKeyDown(KeyCode::LeftAlt) || Input::IsMouseButtonDown(MouseButton::Right))
            return false;

        if (ImGuizmo::IsOver())
            return false;

        ImGui::ClearActiveID();

        auto [mouseX, mouseY] = GetMouseViewportSpace(m_ViewportPanelMouseOver);
        if (mouseX > -1.0f && mouseX < 1.0f && mouseY > -1.0f && mouseY < 1.0f)
        {
            std::vector<SelectionData> selectionData;
            const auto& camera = m_ViewportPanelMouseOver ? m_EditorCamera : m_SecondEditorCamera;
            auto [origin, direction] = CastRay(camera, mouseX, mouseY);

            auto meshEntities = m_CurrentScene->GetAllEntitiesWith<SubmeshComponent>();
            for (auto e : meshEntities)
            {
                Entity entity = {e, m_CurrentScene.Raw()};
                auto& mc = entity.GetComponent<SubmeshComponent>();
                if (auto mesh = AssetManager::GetAsset<Mesh>(mc.Mesh); mesh)
                {
                    if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
                    {
                        auto& submeshes = meshSource->GetSubmeshes();
                        auto& submesh = submeshes[mc.SubmeshIndex];
                        glm::mat4 transform = m_CurrentScene->GetWorldSpaceTransformMatrix(entity);
                        Ray ray = {
                            glm::inverse(transform) * glm::vec4(origin, 1.0f),
                            glm::inverse(glm::mat3(transform)) * direction
                        };

                        float t;
                        if (ray.IntersectsAABB(submesh.BoundingBox, t))
                        {
                            const auto& triangleCache = meshSource->GetTriangleCache(mc.SubmeshIndex);
                            for (const auto& triangle : triangleCache)
                            {
                                if (ray.IntersectsTriangle(triangle.V0.Position, triangle.V1.Position,
                                                           triangle.V2.Position, t))
                                {
                                    selectionData.push_back({entity, &submesh, t});
                                    break;
                                }
                            }
                        }
                    }
                }
            }

            auto staticMeshEntities = m_CurrentScene->GetAllEntitiesWith<StaticMeshComponent>();
            for (auto e : staticMeshEntities)
            {
                Entity entity = {e, m_CurrentScene.Raw()};
                auto& smc = entity.GetComponent<StaticMeshComponent>();
                if (auto staticMesh = AssetManager::GetAsset<StaticMesh>(smc.StaticMesh); staticMesh)
                {
                    if (auto meshSource = AssetManager::GetAsset<MeshSource>(staticMesh->GetMeshSource()); meshSource)
                    {
                        auto& submeshes = meshSource->GetSubmeshes();
                        for (uint32_t i = 0; i < submeshes.size(); i++)
                        {
                            auto& submesh = submeshes[i];
                            glm::mat4 transform = m_CurrentScene->GetWorldSpaceTransformMatrix(entity);
                            Ray ray = {
                                glm::inverse(transform * submesh.Transform) * glm::vec4(origin, 1.0f),
                                glm::inverse(glm::mat3(transform * submesh.Transform)) * direction
                            };

                            float t;
                            if (ray.IntersectsAABB(submesh.BoundingBox, t))
                            {
                                const auto& triangleCache = meshSource->GetTriangleCache(i);
                                for (const auto& triangle : triangleCache)
                                {
                                    if (ray.IntersectsTriangle(triangle.V0.Position, triangle.V1.Position,
                                                               triangle.V2.Position, t))
                                    {
                                        selectionData.push_back({entity, &submesh, t});
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
            }

            std::ranges::sort(selectionData,
                              [](auto& a, auto& b) { return a.Distance < b.Distance; });

            bool ctrlDown = Input::IsKeyDown(KeyCode::LeftControl) || Input::IsKeyDown(KeyCode::RightControl);
            bool shiftDown = Input::IsKeyDown(KeyCode::LeftShift) || Input::IsKeyDown(KeyCode::RightShift);
            if (!ctrlDown)
                SelectionManager::DeselectAll();

            if (!selectionData.empty())
            {
                Entity entity = selectionData.front().Entity;
                if (shiftDown)
                {
                    while (entity.GetParent())
                    {
                        entity = entity.GetParent();
                    }
                }
                if (SelectionManager::IsSelected(SelectionContext::Scene, entity.GetUUID()) && ctrlDown)
                    SelectionManager::Deselect(SelectionContext::Scene, entity.GetUUID());
                else
                    SelectionManager::Select(SelectionContext::Scene, entity.GetUUID());
            }
        }

        return false;
    }

    std::pair<float, float> LibraryLayer::GetMouseViewportSpace(bool primaryViewport)
    {
        auto [mx, my] = ImGui::GetMousePos();
        const auto& viewportBounds = primaryViewport ? m_ViewportBounds : m_SecondViewportBounds;
        mx -= viewportBounds[0].x;
        my -= viewportBounds[0].y;
        auto viewportWidth = viewportBounds[1].x - viewportBounds[0].x;
        auto viewportHeight = viewportBounds[1].y - viewportBounds[0].y;

        return {(mx / viewportWidth) * 2.0f - 1.0f, ((my / viewportHeight) * 2.0f - 1.0f) * -1.0f};
    }

    std::pair<glm::vec3, glm::vec3> LibraryLayer::CastRay(const EditorCamera& camera, const float mx, const float my)
    {
        glm::vec4 mouseClipPos = {mx, my, -1.0f, 1.0f};

        auto inverseProj = glm::inverse(camera.GetProjectionMatrix());
        auto inverseView = glm::inverse(glm::mat3(camera.GetViewMatrix()));

        glm::vec4 ray = inverseProj * mouseClipPos;
        glm::vec3 rayPos = camera.GetPosition();
        glm::vec3 rayDir = inverseView * glm::vec3(ray);

        return {rayPos, rayDir};
    }
}
