#include "alpch.h"
#include "AnimationEditor.h"

#include "Almond/Asset/AssetManager.h"
#include "Almond/Asset/AnimationAssetSerializer.h"
#include "Almond/Core/Events/EditorEvents.h"
#include "Almond/Debug/Profiler.h"
#include "Almond/Editor/EditorApplicationSettings.h"
#include "Almond/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphAsset.h"
#include "Almond/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphNodeEditorModel.h"
#include "Almond/Editor/SelectionManager.h"
#include "Almond/ImGui/CustomTreeNode.h"


namespace Almond
{
    AnimationEditor::AnimationEditor() :
        AssetEditor("Animation Editor")
    {
    }

    void AnimationEditor::SetAsset(const Ref<Asset> &asset)
    {
        m_AnimationAsset = asset.As<AnimationAsset>();

        m_SkeletonSource = m_AnimationAsset->GetSkeletonSource();
        m_RootBoneIndex = m_AnimationAsset->RootBoneIndex();
        m_RootTranslationMask = m_AnimationAsset->GetRootTranslationMask();
        m_RootRotationMask = m_AnimationAsset->GetRootRotationMask();
        m_ExtractRootMotion = m_AnimationAsset->ExtractRootMotion();
        m_DiscardRootMotion = m_AnimationAsset->DiscardRootMotion();

        // create the scene
        m_Scene = Ref<Scene>::Create("AnimationEditor", true);

        m_Scene->CreateEntity("SkyLight").AddComponent<SkyLightComponent>(AssetHandle{0}, 0.8f, 0.0f, true);

        // create a static mesh for each bone in the animation's skeleton
        auto skeletonSource = AssetManager::GetAsset<MeshSource>(m_AnimationAsset->GetSkeletonSource());

        std::filesystem::path sourcePath = "Meshes/Default/Source/Octahedron.glb";
        std::filesystem::path targetPath = "Meshes/Default/Octahedron.almesh";
        auto meshHandle = Library::GetEditorAssetManager()->GetAssetHandleFromFilePath(targetPath);
        if (meshHandle == 0)
        {
            if (std::filesystem::exists(Library::GetActiveAssetDirectory() / sourcePath))
            {
                AssetHandle assetHandle = Library::GetEditorAssetManager()->GetAssetHandleFromFilePath(sourcePath);
                if (AssetManager::GetAsset<Asset>(assetHandle))
                {
                    if (auto mesh = Library::GetEditorAssetManager()->CreateOrReplaceAsset<StaticMesh>(
                        targetPath, assetHandle, false); mesh)
                    {
                        meshHandle = mesh->Handle;
                    }
                }
            }
            else
            {
                AL_CONSOLE_LOG_WARN("Please import the default mesh source files to the following path: {0}",
                                    Library::GetActiveAssetDirectory() / sourcePath);
            }
        }

        if (skeletonSource && meshHandle)
        {
            if (auto *skeleton = skeletonSource->GetSkeleton(); skeleton)
            {
                std::function<void(uint32_t, Entity)> createBone = [this, skeleton, meshHandle, &createBone
                    ](uint32_t boneIndex, const Entity &parentEntity)
                {
                    Entity boneEntity = m_Scene->CreateChildEntity(parentEntity, skeleton->GetBoneName(boneIndex));
                    Entity meshEntity = m_Scene->CreateChildEntity(boneEntity);
                    m_BoneEntityMap[boneIndex] = meshEntity.GetUUID();
                    meshEntity.AddComponent<StaticMeshComponent>(meshHandle);

                    auto &transform = boneEntity.GetComponent<TransformComponent>();
                    transform.Translation = skeleton->GetBoneTranslations().at(boneIndex);
                    transform.SetRotation(skeleton->GetBoneRotations().at(boneIndex));
                    transform.Scale = skeleton->GetBoneScales().at(boneIndex);

                    auto children = skeleton->GetChildBoneIndexes(boneIndex);
                    for (uint32_t childIndex : children)
                    {
                        createBone(childIndex, boneEntity);
                    }
                };

                auto character = m_Scene->CreateEntity("Character");
                createBone(0, character);

                // go through the created entities and set the scale of each mesh based on the distance between
                // each bone and its first child
                for (uint32_t i = 0; i < skeleton->GetNumBones(); i++)
                {
                    if (Entity entity = m_Scene->TryGetEntityWithTag(skeleton->GetBoneName(i)))
                    {
                        auto boneTransform = m_Scene->GetWorldSpaceTransform(entity);
                        auto children = skeleton->GetChildBoneIndexes(i);

                        float scale = 0.25;
                        if (children.empty())
                        {
                            // render leaf bone at 1/2 scale of parent bone, if any
                            if (auto parent = entity.GetParent(); parent)
                            {
                                if (auto meshEntity = m_Scene->TryGetEntityWithUUID(parent.Children().front());
                                    meshEntity)
                                {
                                    scale = meshEntity.GetComponent<TransformComponent>().Scale.x * 0.5f;
                                }
                            }
                        }
                        else
                        {
                            if (auto firstChildBoneEntity = m_Scene->TryGetEntityWithTag(
                                skeleton->GetBoneName(children.front())); firstChildBoneEntity)
                            {
                                TransformComponent firstChildBoneTransform = m_Scene->GetWorldSpaceTransform(
                                    firstChildBoneEntity);
                                glm::vec3 direction = firstChildBoneTransform.Translation - boneTransform.Translation;
                                scale = glm::length(direction);
                            }
                        }

                        if (scale < 0.0001f)
                        {
                            // remove mesh entity (bone entity still exists)
                            m_Scene->DestroyEntity(entity.Children().front());
                        }
                        else
                        {
                            m_Scene->GetEntityWithUUID(entity.Children().front()).GetComponent<TransformComponent>().
                                     Scale = glm::vec3{scale};
                        }
                    }
                }

                // Create new animation graph by copying the default one from Resources
                auto animationGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(m_AnimationGraphHandle);
                if (!animationGraphAsset)
                {
                    animationGraphAsset = Ref<AnimationGraphAsset>::Create();
                    AnimationGraphAssetSerializer::TryLoadData("Resources/Animation/DefaultAnimationGraph.hanimgraph",
                                                               animationGraphAsset);
                    m_AnimationGraphHandle = AssetManager::AddMemoryOnlyAsset(animationGraphAsset);
                }

                // Fill in new animation graph with the Skeleton and Animation assets created (or not) above
                AnimationGraphNodeEditorModel model(animationGraphAsset);
                model.SetSkeletonHandle(skeletonSource->Handle);
                auto animations = choc::value::createArray(1, [this](uint32_t)
                {
                    return Utils::CreateAssetHandleValue<
                        AssetType::Animation>(m_AnimationAsset->Handle);
                });
                model.GetLocalVariables().Set("Animations", animations);
                model.CompileGraph();

                // Add animation graph to entity
                auto &anim = character.AddComponent<AnimationComponent>();
                anim.AnimationGraphHandle = m_AnimationGraphHandle;
                anim.AnimationGraph = model.GetAnimationGraph()->CreateInstance();
                AL_CORE_ASSERT(anim.AnimationGraph);
                // this is Almond's internal animation graph for playing a simple asset. It should not fail to instantiate
                anim.BoneEntityIds = m_Scene->FindBoneEntityIds(character, character,
                                                                anim.AnimationGraph->GetSkeleton());
                anim.RootBoneTransform = m_Scene->FindRootBoneTransform(character, anim.BoneEntityIds);
            }
        }

        m_SceneRenderer = Ref<SceneRenderer>::Create(m_Scene);
    }

    void AnimationEditor::OnOpen()
    {
        if (!m_AnimationAsset)
        {
            SetOpen(false);
        }
    }

    void AnimationEditor::OnClose()
    {
        DeselectAllBones();
        m_Scene = nullptr;
        m_AnimationAsset = nullptr;
        m_BoneEntityMap.clear();
        AssetManager::RemoveAsset(m_AnimationGraphHandle);
    }

    void AnimationEditor::OnEvent(Event &e)
    {
        if (!IsOpen())
        {
            return;
        }

        if (m_ViewportMouseOver)
        {
            m_Camera.OnEvent(e);
        }

        if (m_Scene)
        {
            m_Scene->OnEvent(e);
        }

        EventDispatcher dispatcher(e);

        if (m_ViewportMouseOver)
        {
            dispatcher.Dispatch<KeyPressedEvent>([this](KeyPressedEvent &event)
            {
                return OnKeyPressedEvent(event);
            });
        }

        dispatcher.Dispatch<AssetReloadedEvent>([this](const AssetReloadedEvent &event)
        {
            if (m_Scene)
            {
                m_Scene->OnAssetReloaded(event.AssetHandle);
            }
            return false;
        });
    }

    void AnimationEditor::OnUpdate(Timestep ts)
    {
        if (m_NeedsImport)
        {
            // re-import the asset
            m_NeedsImport = false;
            auto metaData = Library::GetEditorAssetManager()->GetMetadata(m_AnimationAsset->Handle);
            auto animationSource = m_AnimationAsset->GetAnimationSource();
            const auto &animationName = m_AnimationAsset->GetAnimationName();
            m_AnimationAsset = Library::GetEditorAssetManager()->CreateOrReplaceAsset<AnimationAsset>(
                metaData.FilePath, animationSource, m_SkeletonSource, animationName, m_ExtractRootMotion,
                m_RootBoneIndex, m_RootTranslationMask, m_RootRotationMask, m_DiscardRootMotion);
        }

        if (m_Scene)
        {
            m_Camera.SetActive(m_ViewportMouseOver);
            m_Camera.OnUpdate(ts);
            m_Scene->OnUpdateEditor(ts);
            m_Scene->OnRenderEditor(m_SceneRenderer, m_Camera);
        }
    }

    void AnimationEditor::Render()
    {
        m_MainDockID = ImGui::DockSpace(ImGui::GetID(m_Id.c_str()), ImVec2(0, 0), ImGuiDockNodeFlags_AutoHideTabBar);

        UI::ScopedStyle stylePadding(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 2.0f));

        m_WindowClass.ClassId = ImGui::GetID(m_Id.c_str());
        m_WindowClass.DockingAllowUnclassed = false;
        ImGui::SetNextWindowDockID(m_MainDockID);
        DrawAnimationPane();
        auto skeletonSource = AssetManager::GetAsset<MeshSource>(m_AnimationAsset->GetSkeletonSource());
        if (auto *skeleton = skeletonSource->GetSkeleton(); skeleton)
        {
            DrawSkeletonPane(*skeleton);
            DrawPropertiesPane(*skeleton);
        }
    }


    bool AnimationEditor::OnKeyPressedEvent(KeyPressedEvent &e)
    {
        if (Input::IsKeyDown(AL_KEY_LEFT_CONTROL) && !Input::IsMouseButtonDown(MouseButton::Right))
        {
            switch (e.GetKeyCode())
            {
            //case KeyCode::B:
            //	// Toggle bounding boxes 
            //	m_ShowBoundingBoxes = !m_ShowBoundingBoxes;
            //	break;
            case KeyCode::G:
                // Toggle grid
                m_SceneRenderer->GetOptions().ShowGrid = !m_SceneRenderer->GetOptions().ShowGrid;
                e.Handled = true;
                break;
            }

        }

        return false;
    }

    void AnimationEditor::DrawAnimationPane()
    {
        ImGui::SetNextWindowClass(&m_WindowClass);
        if (ImGui::Begin("AnimationEditor", nullptr, ImGuiWindowFlags_NoCollapse))
        {
            m_ViewportMouseOver = ImGui::IsWindowHovered();
            m_ViewportFocused = ImGui::IsWindowFocused();
            auto minBound = ImGui::GetWindowPos();
            auto windowSize = ImGui::GetWindowSize();
            ImVec2 maxBound = {minBound.x + windowSize.x, minBound.y + windowSize.y};
            ImVec2 viewportSize = {maxBound.x - minBound.x, maxBound.y - minBound.y};
            if ((viewportSize.x > 0.0f) && (viewportSize.y > 0.0f))
            {
                m_SceneRenderer->SetViewportSize(static_cast<uint32_t>(viewportSize.x),
                                                 static_cast<uint32_t>(viewportSize.y));
                m_Scene->SetViewportBounds(static_cast<uint32_t>(minBound.x), static_cast<uint32_t>(minBound.y),
                                           static_cast<uint32_t>(maxBound.x), static_cast<uint32_t>(maxBound.y));
                m_Camera.SetViewportBounds(static_cast<uint32_t>(minBound.x), static_cast<uint32_t>(minBound.y),
                                           static_cast<uint32_t>(maxBound.x), static_cast<uint32_t>(maxBound.y));

                if (auto image = m_SceneRenderer->GetFinalPassImage(); image)
                {
                    UI::Image(image, ImGui::GetContentRegionAvail(), {0, 1}, {1, 0});
                }
            }
        }
        ImGui::End();
    }

    bool BoneSearchRecursive(const Skeleton &skeleton, uint32_t boneIndex, const std::string &searchFilter)
    {
        bool hasChildMatchingSearch = false;
        auto children = skeleton.GetChildBoneIndexes(boneIndex);
        for (uint32_t childIndex : children)
        {
            if (UI::IsMatchingSearch(skeleton.GetBoneName(childIndex), searchFilter))
            {
                return true;
            }
            if (BoneSearchRecursive(skeleton, childIndex, searchFilter))
            {
                return true;
            }
        }
        return hasChildMatchingSearch;
    }

    void AnimationEditor::DrawBoneNode(const Skeleton &skeleton, uint32_t boneIndex, const std::string &searchFilter)
    {
        const std::string &name = skeleton.GetBoneName(boneIndex);
        bool hasChildMatchingSearch = BoneSearchRecursive(skeleton, boneIndex, searchFilter);
        if (!UI::IsMatchingSearch(name, searchFilter) && !hasChildMatchingSearch)
        {
            return;
        }
        const float edgeOffset = 4.0f;
        constexpr float rowHeight = 21.0f;
        // ImGui item height tweaks
        auto *window = ImGui::GetCurrentWindow();
        window->DC.CurrLineSize.y = rowHeight;
        ImGui::TableNextRow(0, rowHeight);
        ImGui::TableNextColumn();
        window->DC.CurrLineTextBaseOffset = 3.0f;
        const ImVec2 rowAreaMin = ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), 0).Min;
        const ImVec2 rowAreaMax = {
            ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), ImGui::TableGetColumnCount() - 1).Max.x - 20,
            rowAreaMin.y + rowHeight};
        const bool isSelected = IsBoneSelected(boneIndex);
        ImGuiTreeNodeFlags flags = (isSelected ? ImGuiTreeNodeFlags_Selected : 0) | ImGuiTreeNodeFlags_OpenOnArrow;
        flags |= ImGuiTreeNodeFlags_SpanAvailWidth;
        if (hasChildMatchingSearch)
        {
            flags |= ImGuiTreeNodeFlags_DefaultOpen;
        }
        if (skeleton.GetChildBoneIndexes(boneIndex).empty())
        {
            flags |= ImGuiTreeNodeFlags_Leaf;
        }
        const std::string strID = std::format("{0}{1}", name, boneIndex);
        ImGui::PushClipRect(rowAreaMin, rowAreaMax, false);
        bool isRowHovered, held;
        bool isRowClicked = ImGui::ButtonBehavior(
            ImRect(rowAreaMin, rowAreaMax),
            ImGui::GetID(strID.c_str()),
            &isRowHovered,
            &held,
            ImGuiButtonFlags_AllowItemOverlap | ImGuiButtonFlags_PressedOnClickRelease |
            ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight
            );
        bool wasRowRightClicked = ImGui::IsMouseReleased(ImGuiMouseButton_Right);
        ImGui::SetItemAllowOverlap();
        ImGui::PopClipRect();
        auto isAnyDescendantSelected = [this, &skeleton](uint32_t boneIndex, auto isAnyDescendantSelected) -> bool
        {
            if (IsBoneSelected(boneIndex))
            {
                return true;
            }
            for (auto childBoneIndex : skeleton.GetChildBoneIndexes(boneIndex))
            {
                if (isAnyDescendantSelected(childBoneIndex, isAnyDescendantSelected))
                {
                    return true;
                }
            }
            return false;
        };
        auto fillRowWithColour = [](const ImColor &colour)
        {
            for (int column = 0; column < ImGui::TableGetColumnCount(); column++)
            {
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, colour, column);
            }
        };
        const bool isWindowFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
        if (isSelected)
        {
            if (isWindowFocused || UI::NavigatedTo())
            {
                fillRowWithColour(Colors::Theme::selection);
            }
            else
            {
                const ImColor col = UI::ColorWithMultipliedValue(Colors::Theme::selection, 0.9f);
                fillRowWithColour(UI::ColorWithMultipliedSaturation(col, 0.7f));
            }
        }
        else if (isRowHovered)
        {
            fillRowWithColour(Colors::Theme::groupHeader);
        }
        else if (isAnyDescendantSelected(boneIndex, isAnyDescendantSelected))
        {
            fillRowWithColour(Colors::Theme::selectionMuted);
        }
        if (isSelected)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::backgroundDark);
        }
        // Tree node
        //----------
        // TODO: clean up this mess
        ImGuiContext &g = *GImGui;
        auto &style = ImGui::GetStyle();
        const ImVec2 label_size = ImGui::CalcTextSize(strID.c_str(), nullptr, false);
        const ImVec2 padding = ((flags & ImGuiTreeNodeFlags_FramePadding))
            ? style.FramePadding
            : ImVec2(style.FramePadding.x, ImMin(window->DC.CurrLineTextBaseOffset, style.FramePadding.y));
        const float text_offset_x = g.FontSize + padding.x * 2; // Collapser arrow width + Spacing
        const float text_offset_y = ImMax(padding.y, window->DC.CurrLineTextBaseOffset);
        // Latch before ItemSize changes it
        const float text_width = g.FontSize + (label_size.x > 0.0f ? label_size.x + padding.x * 2 : 0.0f);
        // Include collapser
        ImVec2 text_pos(window->DC.CursorPos.x + text_offset_x, window->DC.CursorPos.y + text_offset_y);
        const float arrow_hit_x1 = (text_pos.x - text_offset_x) - style.TouchExtraPadding.x;
        const float arrow_hit_x2 = (text_pos.x - text_offset_x) + (g.FontSize + padding.x * 2.0f) + style.
            TouchExtraPadding.x;
        const bool is_mouse_x_over_arrow = (g.IO.MousePos.x >= arrow_hit_x1 && g.IO.MousePos.x < arrow_hit_x2);
        bool previousState = ImGui::TreeNodeBehaviorIsOpen(ImGui::GetID(strID.c_str()));
        if (is_mouse_x_over_arrow && isRowClicked)
        {
            ImGui::SetNextItemOpen(!previousState);
        }
        if (!isSelected && isAnyDescendantSelected(boneIndex, isAnyDescendantSelected))
        {
            ImGui::SetNextItemOpen(true);
        }
        const bool opened = ImGui::TreeNodeWithIcon(nullptr, ImGui::GetID(strID.c_str()), flags, name.c_str(), nullptr);
        int32_t rowIndex = ImGui::TableGetRowIndex();
        if (rowIndex >= m_FirstSelectedRow && rowIndex <= m_LastSelectedRow && !IsBoneSelected(boneIndex) &&
            m_ShiftSelectionRunning)
        {
            SelectBone(boneIndex);
            if (GetSelectedBoneCount() == (m_LastSelectedRow - m_FirstSelectedRow) + 1)
            {
                m_ShiftSelectionRunning = false;
            }
        }
        if (isRowClicked)
        {
            bool ctrlDown = Input::IsKeyDown(KeyCode::LeftControl) || Input::IsKeyDown(KeyCode::RightControl);
            bool shiftDown = Input::IsKeyDown(KeyCode::LeftShift) || Input::IsKeyDown(KeyCode::RightShift);
            if (shiftDown && GetSelectedBoneCount() > 0)
            {
                DeselectAllBones();
                if (rowIndex < m_FirstSelectedRow)
                {
                    m_LastSelectedRow = m_FirstSelectedRow;
                    m_FirstSelectedRow = rowIndex;
                }
                else
                {
                    m_LastSelectedRow = rowIndex;
                }
                m_ShiftSelectionRunning = true;
            }
            else if (!ctrlDown || shiftDown)
            {
                DeselectAllBones();
                SelectBone(boneIndex);
                m_FirstSelectedRow = rowIndex;
                m_LastSelectedRow = -1;
            }
            else
            {
                if (isSelected)
                {
                    DeselectBone(boneIndex);
                }
                else
                {
                    SelectBone(boneIndex);
                }
            }
        }
        if (isSelected)
        {
            ImGui::PopStyleColor();
        }
        ImGui::TableNextColumn();
        // Type ?
        // Visible ?
        // Draw children
        //--------------
        if (opened)
        {
            for (auto childIndex : skeleton.GetChildBoneIndexes(boneIndex))
            {
                DrawBoneNode(skeleton, childIndex, searchFilter);
            }
            ImGui::TreePop();
        }
    }

    void AnimationEditor::SelectBone(uint32_t boneIndex)
    {
        m_SelectedBones.insert(boneIndex);
        SelectionManager::Select(m_Scene->GetUUID(), m_BoneEntityMap[boneIndex]);
    }

    void AnimationEditor::DeselectBone(uint32_t boneIndex)
    {
        m_SelectedBones.erase(boneIndex);
        SelectionManager::Deselect(m_Scene->GetUUID(), m_BoneEntityMap[boneIndex]);
    }

    void AnimationEditor::DeselectAllBones()
    {
        SelectionManager::DeselectAll(m_Scene->GetUUID());
        m_SelectedBones.clear();
    }

    bool AnimationEditor::IsBoneSelected(uint32_t boneIndex) const
    {
        return m_SelectedBones.contains(boneIndex);
    }

    uint32_t AnimationEditor::GetSelectedBoneCount() const
    {
        return static_cast<uint32_t>(m_SelectedBones.size());
    }

    void AnimationEditor::DrawSkeletonPane(const Skeleton &skeleton)
    {
        AL_PROFILE_FUNC();
        
        ImGui::SetNextWindowClass(&m_WindowClass);
		if (ImGui::Begin("Skeleton", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollWithMouse))
		{
			//s_ActiveSelectionContext = m_SelectionContext;
			//m_IsWindowFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
            constexpr float edgeOffset = 4.0f;
			UI::ShiftCursorX(edgeOffset * 3.0f);
			UI::ShiftCursorY(edgeOffset * 2.0f);
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - edgeOffset * 3.0f);
			static std::string searchedString;
			//if (s_ActivateSearchWidget)
			//{
			//	ImGui::SetKeyboardFocusHere();
			//	s_ActivateSearchWidget = false;
			//}
			UI::Widgets::SearchWidget(searchedString);
			ImGui::Spacing();
			ImGui::Spacing();
			// Bone list
			//----------
			UI::ScopedStyle cellPadding(ImGuiStyleVar_CellPadding, ImVec2(4.0f, 0.0f));
			// Table
			{
				// Scrollable Table uses a child window internally
				UI::ScopedColor tableBg(ImGuiCol_ChildBg, Colors::Theme::backgroundDark);
				ImGuiTableFlags tableFlags = ImGuiTableFlags_NoPadInnerX
					| ImGuiTableFlags_Resizable
					| ImGuiTableFlags_Reorderable
					| ImGuiTableFlags_ScrollY
					/*| ImGuiTableFlags_RowBg *//*| ImGuiTableFlags_Sortable*/;
                constexpr int numColumns = 3;
				if (ImGui::BeginTable("##BoneHierarchy-Table", numColumns, tableFlags, ImVec2(ImGui::GetContentRegionAvail())))
				{
					ImGui::TableSetupColumn("Label");
					ImGui::TableSetupColumn("Type");
					ImGui::TableSetupColumn("Visibility");
					// Headers
					{
						const ImU32 colActive = UI::ColorWithMultipliedValue(Colors::Theme::groupHeader, 1.2f);
						UI::ScopedColorStack headerColours(
							ImGuiCol_HeaderHovered, colActive,
							ImGuiCol_HeaderActive, colActive
						);
						ImGui::TableSetupScrollFreeze(ImGui::TableGetColumnCount(), 1);
						ImGui::TableNextRow(ImGuiTableRowFlags_Headers, 22.0f);
						for (int column = 0; column < ImGui::TableGetColumnCount(); column++)
						{
							ImGui::TableSetColumnIndex(column);
							const char* column_name = ImGui::TableGetColumnName(column);
							UI::ScopedID columnID(column);
							UI::ShiftCursor(edgeOffset * 3.0f, edgeOffset * 2.0f);
							ImGui::TableHeader(column_name);
							UI::ShiftCursor(-edgeOffset * 3.0f, -edgeOffset * 2.0f);
						}
						ImGui::SetCursorPosX(ImGui::GetCurrentTable()->OuterRect.Min.x);
						UI::Draw::Underline(true, 0.0f, 5.0f);
					}
					// List
					{
						UI::ScopedColorStack entitySelection(
							ImGuiCol_Header, IM_COL32_DISABLE,
							ImGuiCol_HeaderHovered, IM_COL32_DISABLE,
							ImGuiCol_HeaderActive, IM_COL32_DISABLE
						);
						DrawBoneNode(skeleton, 0, searchedString);
					}
					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Spacing();
					ImGui::Dummy(ImVec2(0, 50.0f));
					//if (ImGui::BeginPopupContextWindow(nullptr, ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems))
					//{
					//	DrawEntityCreateMenu({});
					//	ImGui::EndPopup();
					//}
					ImGui::EndTable();
				}
			}
			//s_WindowBounds = ImGui::GetCurrentWindow()->Rect();
		}
		ImGui::End();
    }

    void AnimationEditor::DrawPropertiesPane(const Skeleton &skeleton)
    {
        ImGui::SetNextWindowClass(&m_WindowClass);
        if (ImGui::Begin("Properties##Animation", nullptr,
                         ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollWithMouse))
        {
            UI::BeginPropertyGrid();
            auto skeletonAssetHandle = m_AnimationAsset->GetSkeletonSource();
            UI::PropertyAssetReferenceError error;
            if (UI::PropertyAssetReference<SkeletonAsset>("Skeleton", skeletonAssetHandle, "", &error))
            {
                m_NeedsImport = true;
            }
            if (UI::Property("Extract Motion", m_ExtractRootMotion,
                             "If left unticked, the asset is used as-is without a root motion track.  If ticked, motion will be extracted per the following settings."))
            {
                m_NeedsImport = true;
            }
            {
                UI::ScopedDisable disable(!m_ExtractRootMotion);
                if (UI::PropertyDropdown("From Bone", skeleton.GetBoneNames(), skeleton.GetNumBones(), &m_RootBoneIndex,
                                         "Which bone will motion be extracted from."))
                {
                    m_NeedsImport = true;
                }
                if (UI::Property("Root Translation Mask", m_RootTranslationMask,
                                 "These components of the selected bone's translation (in model-space) will be extracted."))
                {
                    m_NeedsImport = true;
                }
                if (UI::Property("Root Rotation Mask", m_RootRotationMask,
                                 "These components of the selected bone's rotation (in model-space) will be extracted."))
                {
                    m_NeedsImport = true;
                }
                std::map<int, const std::string_view> options = {{0, "Use as root motion"},
                                                                 {1, "Discard (animation will play in-place)"}};
                std::map<int, const std::string_view> optionsHelp = {
                    {0, "The extracted motion will be used as the asset's root motion track."},
                    {1,
                     "The extracted motion will be discarded.  This is useful to convert assets where the root bone moves to play 'in-place'."}};
                int rootMotionChosenOption = m_DiscardRootMotion ? 1 : 0;
                if (UI::PropertyRadio("", rootMotionChosenOption, options, "", optionsHelp))
                {
                    m_DiscardRootMotion = (rootMotionChosenOption == 1);
                    m_NeedsImport = true;
                }
            }
            UI::EndPropertyGrid();
        }
        ImGui::End();
    }
}
