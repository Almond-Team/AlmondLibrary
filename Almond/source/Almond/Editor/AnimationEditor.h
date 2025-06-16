#pragma once

#include "AssetEditorPanel.h"
#include "Almond/Animation/Animation.h"
#include "Almond/Editor/EditorCamera.h"
#include "Almond/Renderer/SceneRenderer.h"
#include "Almond/Scene/Entity.h"
#include "Almond/Scene/Scene.h"

namespace Almond
{
    class AnimationEditor : public AssetEditor
    {
    public:
        AnimationEditor();

        virtual void SetAsset(const Ref<Asset> &asset) override;

    private:
        virtual void OnOpen() override;
        virtual void OnClose() override;
        virtual void OnEvent(Event &e) override;
        virtual void OnUpdate(Timestep ts) override;
        virtual void Render() override;

        bool OnKeyPressedEvent(KeyPressedEvent &e);

        void DrawAnimationPane();
        void DrawSkeletonPane(const Skeleton& skeleton);
        void DrawPropertiesPane(const Skeleton& skeleton);

        void DrawBoneNode(const Skeleton& skeleton, uint32_t boneIndex, const std::string& searchFilter);
        void SelectBone(uint32_t boneIndex);
        void DeselectBone(uint32_t boneIndex);
        void DeselectAllBones();
        bool IsBoneSelected(uint32_t boneIndex) const;
        uint32_t GetSelectedBoneCount() const;

    private:
        EditorCamera m_Camera{ 45.0f, 1280.0f, 720.0f, 0.1f, 1000.0f };
        std::unordered_map<ImGuiID, ImGuiID> m_DockIDs;
        std::unordered_map<uint32_t, UUID> m_BoneEntityMap;
        std::unordered_set<uint32_t> m_SelectedBones;
        ImGuiWindowClass m_WindowClass;
        ImGuiID m_MainDockID = 0;
        Ref<AnimationAsset> m_AnimationAsset;

        Ref<Scene> m_Scene;
        Ref<SceneRenderer> m_SceneRenderer;

        AssetHandle m_AnimationGraphHandle = 0;

        AssetHandle m_SkeletonSource = 0;
        AssetHandle m_BoneMeshHandle = 0;
        int m_RootBoneIndex = 0;
        int32_t m_FirstSelectedRow = -1;
        int32_t m_LastSelectedRow = -1;
        glm::bvec3 m_RootTranslationMask = glm::bvec3(true);
        glm::bvec3 m_RootRotationMask = glm::bvec3(true);
        bool m_IsExtractRootMotion = false;
        bool m_IsDiscardRootMotion = false;
        bool m_ViewportMouseOver = false;
        bool m_ViewportFocused = false;
        bool m_NeedsImport = false;
        bool m_ShiftSelectionRunning = false;
    };
}
