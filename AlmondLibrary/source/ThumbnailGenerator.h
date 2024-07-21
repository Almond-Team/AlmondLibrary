#pragma once

#include "Almond/Renderer/SceneRenderer.h"
#include "Almond/Renderer/RenderCommandBuffer.h"
#include "Almond/Scene/Scene.h"
#include "Almond/Scene/Entity.h"

namespace Almond
{
    struct ThumbnailImage
    {
        Ref<Image2D> Image;
        uint64_t LastWriteTime;

        operator bool() const { return static_cast<bool>(Image); }
    };

    class AssetThumbnailGenerator : public RefCounted
    {
    public:
        // Setup Scene and SceneRenderer as required
        virtual void OnPrepare(AssetHandle assetHandle, Ref<Scene> scene, Ref<SceneRenderer> sceneRenderer) = 0;
        // Undo all Scene/SceneRenderer changes
        virtual void OnFinish(AssetHandle assetHandle, Ref<Scene> scene, Ref<SceneRenderer> sceneRenderer) = 0;
    };

    class ThumbnailGenerator : public RefCounted
    {
    public:
        ThumbnailGenerator();
        ~ThumbnailGenerator() override;

        Ref<Image2D> GenerateThumbnail(const AssetHandle& handle);

    private:
        Ref<Scene> m_Scene, m_EnvironmentScene;
        Ref<SceneRenderer> m_SceneRenderer;
        Ref<RenderCommandBuffer> m_RenderCommandBuffer;

        Entity m_CameraEntity;
        glm::vec3 m_CameraForward;

        uint32_t m_Width = 256, m_Height = 256;

        std::unordered_map<AssetType, Ref<AssetThumbnailGenerator>> m_AssetThumbnailGenerators;
    };
}
