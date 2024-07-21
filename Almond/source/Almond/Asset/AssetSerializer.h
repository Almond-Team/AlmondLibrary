#pragma once

#include "AssetMetadata.h"
#include "MeshColliderAsset.h"

#include "Almond/Serialization/FileStream.h"
#include "Almond/Serialization/AssetPackFile.h"

namespace Almond
{
    class MaterialAsset;
    class MeshColliderAsset;
    class PhysicsMaterial;
    class Scene;
    struct SoundConfig;

    struct AssetSerializationInfo
    {
        uint64_t Offset = 0;
        uint64_t Size = 0;
    };

    class AssetSerializer
    {
    public:
        virtual void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const = 0;
        virtual bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const = 0;

        virtual bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                          AssetSerializationInfo& outInfo) const = 0;
        virtual Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                                    const AssetPackFile::AssetInfo& assetInfo) const = 0;
    };

    class TextureSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override
        {
        }

        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;
    };

    class FontSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override
        {
        }

        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;
    };

    class MaterialAssetSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;

    private:
        std::string SerializeToYAML(Ref<MaterialAsset> materialAsset) const;
        bool DeserializeFromYAML(const std::string& yamlString, Ref<MaterialAsset>& targetMaterialAsset,
                                 const AssetHandle& handle) const;
    };

    class EnvironmentSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override
        {
        }

        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;
    };

    class AudioFileSourceSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;
    };

    class SoundConfigSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;

    private:
        std::string SerializeToYAML(Ref<SoundConfig> soundConfig) const;
        bool DeserializeFromYAML(const std::string& yamlString, Ref<SoundConfig> targetSoundConfig) const;
    };

    class SceneAssetSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;
        Ref<Scene> DeserializeSceneFromAssetPack(FileStreamReader& stream,
                                                 const AssetPackFile::SceneInfo& sceneInfo) const;
    };

    class MeshColliderSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;

    private:
        std::string SerializeToYAML(Ref<MeshColliderAsset> meshCollider) const;
        bool DeserializeFromYAML(const std::string& yamlString, Ref<MeshColliderAsset> targetMeshCollider) const;
    };

    class ScriptFileSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;
    };
}
