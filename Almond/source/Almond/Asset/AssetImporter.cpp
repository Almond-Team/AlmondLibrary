#include "alpch.h"
#include "AssetImporter.h"
#include "AssetManager.h"
#include "AnimationAssetSerializer.h"
#include "MeshSerializer.h"
#include "SoundGraphSerializer.h"

#include "Almond/Debug/Profiler.h"

namespace Almond
{
    void AssetImporter::Init()
    {
        s_Serializers.clear();
        s_Serializers[AssetType::Texture] = CreateScope<TextureSerializer>();
        s_Serializers[AssetType::Mesh] = CreateScope<MeshSerializer>();
        s_Serializers[AssetType::StaticMesh] = CreateScope<StaticMeshSerializer>();
        s_Serializers[AssetType::MeshSource] = CreateScope<MeshSourceSerializer>();
        s_Serializers[AssetType::Material] = CreateScope<MaterialAssetSerializer>();
        s_Serializers[AssetType::EnvMap] = CreateScope<EnvironmentSerializer>();
        s_Serializers[AssetType::Audio] = CreateScope<AudioFileSourceSerializer>();
        s_Serializers[AssetType::SoundConfig] = CreateScope<SoundConfigSerializer>();
        s_Serializers[AssetType::Scene] = CreateScope<SceneAssetSerializer>();
        s_Serializers[AssetType::Font] = CreateScope<FontSerializer>();
        s_Serializers[AssetType::MeshCollider] = CreateScope<MeshColliderSerializer>();
        s_Serializers[AssetType::SoundGraphSound] = CreateScope<SoundGraphGraphSerializer>();
        s_Serializers[AssetType::Skeleton] = CreateScope<SkeletonAssetSerializer>();
        s_Serializers[AssetType::Animation] = CreateScope<AnimationAssetSerializer>();
        s_Serializers[AssetType::AnimationGraph] = CreateScope<AnimationGraphAssetSerializer>();
    }

    void AssetImporter::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset)
    {
        if (!s_Serializers.contains(metadata.Type))
        {
            AL_CORE_WARN("There's currently no importer for assets of type {0}", metadata.FilePath.stem().string());
            return;
        }

        s_Serializers[asset->GetAssetType()]->Serialize(metadata, asset);
    }

    void AssetImporter::Serialize(const Ref<Asset>& asset)
    {
        const AssetMetadata& metadata = Library::GetEditorAssetManager()->GetMetadata(asset->Handle);
        Serialize(metadata, asset);
    }

    bool AssetImporter::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset)
    {
        AL_PROFILE_FUNC("AssetImporter::TryLoadData");

        if (!s_Serializers.contains(metadata.Type))
        {
            AL_CORE_WARN("There's currently no importer for assets of type {0}", metadata.FilePath.stem().string());
            return false;
        }

        // AL_CORE_TRACE("AssetImporter::TryLoadData - {}", metadata.FilePath);
        return s_Serializers[metadata.Type]->TryLoadData(metadata, asset);
    }

    void AssetImporter::RegisterDependencies(const AssetMetadata& metadata)
    {
        if (!s_Serializers.contains(metadata.Type))
        {
            AL_CORE_WARN("There's currently no importer for assets of type {0}", metadata.FilePath.stem().string());
            return;
        }
        s_Serializers[metadata.Type]->RegisterDependencies(metadata);
    }

    bool AssetImporter::SerializeToAssetPack(const AssetHandle& handle, FileStreamWriter& stream,
                                             AssetSerializationInfo& outInfo)
    {
        outInfo.Size = 0;

        if (!AssetManager::IsAssetHandleValid(handle))
            return false;

        if (auto asset = AssetManager::GetAsset<Asset>(handle); !asset)
        {
            AL_CORE_WARN("Failed to get asset with handle {0}", handle);
            return false;
        }

        AssetType type = AssetManager::GetAssetType(handle);
        if (!s_Serializers.contains(type))
        {
            const auto& metadata = Library::GetEditorAssetManager()->GetMetadata(handle);
            AL_CORE_WARN("There's currently no serializer for assets of type {0}", metadata.FilePath.stem().string());
            return false;
        }

        return s_Serializers[type]->SerializeToAssetPack(handle, stream, outInfo);
    }

    Ref<Asset> AssetImporter::DeserializeFromAssetPack(FileStreamReader& stream,
                                                       const AssetPackFile::AssetInfo& assetInfo)
    {
        auto assetType = static_cast<AssetType>(assetInfo.Type);
        if (!s_Serializers.contains(assetType))
            return nullptr;

        return s_Serializers[assetType]->DeserializeFromAssetPack(stream, assetInfo);
    }

    Ref<Scene> AssetImporter::DeserializeSceneFromAssetPack(FileStreamReader& stream,
                                                            const AssetPackFile::SceneInfo& sceneInfo)
    {
        auto assetType = AssetType::Scene;
        if (!s_Serializers.contains(assetType))
            return nullptr;

        auto sceneAssetSerializer = static_cast<SceneAssetSerializer*>(s_Serializers[assetType].get());
        return sceneAssetSerializer->DeserializeSceneFromAssetPack(stream, sceneInfo);
    }

    std::unordered_map<AssetType, Scope<AssetSerializer>> AssetImporter::s_Serializers;
}
