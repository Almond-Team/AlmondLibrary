#include "alpch.h"
#include "AnimationEditor.h"

#include "Almond/Asset/AssetManager.h"
#include "Almond/Asset/AnimationAssetSerializer.h"
#include "Almond/Core/Events/EditorEvents.h"
#include "Almond/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphAsset.h"
#include "Almond/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphNodeEditorModel.h"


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

        std::filesystem::path sourcePath = "Meshes/Source/Default/Octahedron.glb";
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
        m_Scene = nullptr;
        m_AnimationAsset = nullptr;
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
            ImVec2 maxBound = { minBound.x + windowSize.x, minBound.y + windowSize.y };
            ImVec2 viewportSize = { maxBound.x - minBound.x, maxBound.y - minBound.y };
            if ((viewportSize.x > 0.0f) && (viewportSize.y > 0.0f))
            {
                m_SceneRenderer->SetViewportSize(static_cast<uint32_t>(viewportSize.x), static_cast<uint32_t>(viewportSize.y));
                m_Scene->SetViewportBounds(static_cast<uint32_t>(minBound.x), static_cast<uint32_t>(minBound.y), static_cast<uint32_t>(maxBound.x), static_cast<uint32_t>(maxBound.y));
                m_Camera.SetViewportBounds(static_cast<uint32_t>(minBound.x), static_cast<uint32_t>(minBound.y), static_cast<uint32_t>(maxBound.x), static_cast<uint32_t>(maxBound.y));

                if (auto image = m_SceneRenderer->GetFinalPassImage(); image)
                {
                    UI::Image(image, ImGui::GetContentRegionAvail(), { 0, 1 }, { 1, 0 });
                }
            }
        }
        ImGui::End();
    }

    void AnimationEditor::DrawSkeletonPane(const Skeleton& skeleton)
    {
        ImGui::SetNextWindowClass(&m_WindowClass);
        if (ImGui::Begin("Skeleton", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollWithMouse))
        {
        }
        ImGui::End();
    }

    void AnimationEditor::DrawPropertiesPane(const Skeleton& skeleton)
	{
		ImGui::SetNextWindowClass(&m_WindowClass);
		if (ImGui::Begin("Properties##Animation", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollWithMouse))
		{
			UI::BeginPropertyGrid();
			auto skeletonAssetHandle = m_AnimationAsset->GetSkeletonSource();
			UI::PropertyAssetReferenceError error;
			if (UI::PropertyAssetReference<SkeletonAsset>("Skeleton", skeletonAssetHandle, "", &error))
			{
				m_NeedsImport = true;
			}
			if (UI::Property("Extract Motion", m_ExtractRootMotion, "If left unticked, the asset is used as-is without a root motion track.  If ticked, motion will be extracted per the following settings."))
			{
				m_NeedsImport = true;
			}
			{
				UI::ScopedDisable disable(!m_ExtractRootMotion);
				if (UI::PropertyDropdown("From Bone", skeleton.GetBoneNames(), skeleton.GetNumBones(), &m_RootBoneIndex, "Which bone will motion be extracted from."))
				{
					m_NeedsImport = true;
				}
				if (UI::Property("Root Translation Mask", m_RootTranslationMask, "These components of the selected bone's translation (in model-space) will be extracted."))
				{
					m_NeedsImport = true;
				}
				if (UI::Property("Root Rotation Mask", m_RootRotationMask, "These components of the selected bone's rotation (in model-space) will be extracted."))
				{
					m_NeedsImport = true;
				}
				std::map<int, const std::string_view> options = { {0, "Use as root motion"}, {1, "Discard (animation will play in-place)"} };
				std::map<int, const std::string_view> optionsHelp = { {0, "The extracted motion will be used as the asset's root motion track."}, {1, "The extracted motion will be discarded.  This is useful to convert assets where the root bone moves to play 'in-place'."} };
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
