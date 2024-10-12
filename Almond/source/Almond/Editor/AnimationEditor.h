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

        bool OnKeyPressedEvent(const KeyPressedEvent &e);

    private:
        Ref<AnimationAsset> m_AnimationAsset;

        Ref<Scene> m_Scene;
        Ref<SceneRenderer> m_SceneRenderer;
        EditorCamera m_Camera{45.0f, 1280.0f, 720.0f, 0.1f, 1000.0f};

        AssetHandle m_AnimationGraphHandle = 0;

        bool m_ViewportMouseOver = false;
        bool m_ViewportFocused = false;

    };
}
