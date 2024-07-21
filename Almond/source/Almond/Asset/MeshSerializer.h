#pragma once

#include "Almond/Asset/AssetSerializer.h"
#include "Almond/Serialization/FileStream.h"
#include "Almond/Renderer/Mesh.h"

namespace Almond
{
    class MeshSourceSerializer : public AssetSerializer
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

    class MeshSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;

    private:
        std::string SerializeToYAML(Ref<Mesh> mesh) const;
        bool DeserializeFromYAML(const std::string& yamlString, Ref<Mesh>& targetMesh) const;
    };

    class StaticMeshSerializer : public AssetSerializer
    {
    public:
        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;

    private:
        std::string SerializeToYAML(Ref<StaticMesh> staticMesh) const;
        bool DeserializeFromYAML(const std::string& yamlString, Ref<StaticMesh>& targetStaticMesh) const;
    };
}
