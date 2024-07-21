#pragma once

#include <filesystem>
#include <map>

#include "Almond/Core/UUID.h"
#include "Almond/Asset/Asset.h"
#include "Almond/Scene/Scene.h"

#include "AssetPackSerializer.h"
#include "AssetPackFile.h"

namespace Almond
{
    class AssetPack : public RefCounted
    {
    public:
        AssetPack() = default;
        AssetPack(std::filesystem::path path);

        void AddAsset(Ref<Asset> asset);

        void Serialize();

        Ref<Scene> LoadScene(const AssetHandle& sceneHandle);
        Ref<Asset> LoadAsset(AssetHandle sceneHandle, AssetHandle assetHandle);

        bool IsAssetHandleValid(const AssetHandle& assetHandle) const;
        bool IsAssetHandleValid(const AssetHandle& sceneHandle, AssetHandle assetHandle) const;

        Buffer ReadAppBinary();
        uint64_t GetBuildVersion() const;

        AssetType GetAssetType(AssetHandle sceneHandle, AssetHandle assetHandle) const;

        // This will create a complete asset pack from ALL referenced assets
        // in currently active project. This should change in the future to
        // take in a Ref<Project> or something when the AssetManager becomes
        // non-static, but since it is static at the moment this is what we get
        static Ref<AssetPack> CreateFromActiveLibrary(std::atomic<float>& progress);
        static Ref<AssetPack> Load(const std::filesystem::path& path);
        static Ref<AssetPack> LoadActiveLibrary();

    private:
        std::filesystem::path m_Path;
        AssetPackFile m_File;

        AssetPackSerializer m_Serializer;

        std::unordered_set<AssetHandle> m_AssetHandleIndex;
    };
}
