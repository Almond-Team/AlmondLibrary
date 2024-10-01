#pragma once

#include "Almond/Asset/AssetSerializer.h"

namespace Almond
{
    class AnimationAsset;
    class AnimationGraphAsset;
    class SkeletonAsset;

    class SkeletonAssetSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;
        virtual void RegisterDependencies(const AssetMetadata& metadata) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;

    private:
        void RegisterDependenciesFromYAML(const std::string& yamlString, const AssetHandle& handle) const;
    };

    class AnimationAssetSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;
        virtual void RegisterDependencies(const AssetMetadata& metadata) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;

    private:
        void RegisterDependenciesFromYAML(const std::string& yamlString, const AssetHandle& handle) const;
    };

    class AnimationGraphAssetSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;
        virtual void RegisterDependencies(const AssetMetadata& metadata) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;

        static bool TryLoadData(const std::filesystem::path& path, Ref<AnimationGraphAsset>& asset);
    };
}
