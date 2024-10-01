#pragma once

#include "AssetSerializer.h"

#include "Almond/Serialization/FileStream.h"
#include "Almond/Scene/Scene.h"

namespace Almond
{
    class AssetImporter
    {
    public:
        static void Init();
        static void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset);
        static void Serialize(const Ref<Asset>& asset);
        static bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset);
        static void RegisterDependencies(const AssetMetadata& metadata);

        static bool SerializeToAssetPack(const AssetHandle& handle, FileStreamWriter& stream,
                                         AssetSerializationInfo& outInfo);
        static Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream, const AssetPackFile::AssetInfo& assetInfo);
        static Ref<Scene> DeserializeSceneFromAssetPack(FileStreamReader& stream,
                                                        const AssetPackFile::SceneInfo& assetInfo);

    private:
        static std::unordered_map<AssetType, Scope<AssetSerializer>> s_Serializers;
    };
}
