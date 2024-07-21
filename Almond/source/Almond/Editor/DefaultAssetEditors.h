#pragma once

#include "AssetEditorPanel.h"
#include "Almond/Renderer/Mesh.h"

#include "Almond/Editor/SceneHierarchyPanel.h"

namespace Audio
{
    struct SoundConfig;
}

namespace Almond
{
    class AnimationControllerAsset;
    struct SoundConfig;

    class MaterialEditor : public AssetEditor
    {
    public:
        MaterialEditor();

        virtual void SetAsset(const Ref<Asset>& asset) override
        {
            m_MaterialAsset = static_cast<Ref<MaterialAsset>>(asset);
        }

    private:
        virtual void OnOpen() override;
        virtual void OnClose() override;
        virtual void Render() override;

    private:
        Ref<MaterialAsset> m_MaterialAsset;
    };

    class TextureViewer : public AssetEditor
    {
    public:
        TextureViewer();

        virtual void SetAsset(const Ref<Asset>& asset) override { m_Asset = static_cast<Ref<Texture>>(asset); }

    private:
        virtual void OnOpen() override;
        virtual void OnClose() override;
        virtual void Render() override;

    private:
        Ref<Texture> m_Asset;
    };

    class AudioFileViewer : public AssetEditor
    {
    public:
        AudioFileViewer();

        virtual void SetAsset(const Ref<Asset>& asset) override;

    private:
        virtual void OnOpen() override;
        virtual void OnClose() override;
        virtual void Render() override;

    private:
        Ref<AudioFile> m_Asset;
    };

    class SoundConfigEditor : public AssetEditor
    {
    public:
        SoundConfigEditor();

        virtual void SetAsset(const Ref<Asset>& asset) override;

    private:
        virtual void OnOpen() override;
        virtual void OnClose() override;
        virtual void Render() override;

    private:
        Ref<SoundConfig> m_Asset;
    };
}
