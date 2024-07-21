#include "alpch.h"
#include "AssetPack.h"

#include <ranges>

#include "Almond/Asset/AssetManager.h"
#include "Almond/Audio/SoundObject.h"
#include "Almond/Core/Platform.h"
#include "Almond/Scene/Scene.h"
#include "Almond/Scene/SceneSerializer.h"

#include "Almond/Audio/AudioEvents/AudioCommandRegistry.h"
#include "Almond/Editor/NodeGraphEditor/SoundGraph/SoundGraphAsset.h"

namespace Almond
{
    AssetPack::AssetPack(std::filesystem::path path)
        : m_Path(std::move(path))
    {
    }

    void AssetPack::AddAsset(Ref<Asset> asset)
    {
#if 0
		if (!asset)
			return;
		AL_CORE_ASSERT(asset);

		AssetHandle handle = asset->Handle;

		auto& assetMap = m_File.Index.Assets;
		if (assetMap.find(handle) != assetMap.end())
		{
			AL_CORE_WARN_TAG("AssetPack", "Asset already present in asset pack");
			return;
		}

		AssetPackFile::AssetInfo& info = assetMap[handle];
		info.Type = (uint16_t)asset->GetAssetType();
#endif
    }

    void AssetPack::Serialize()
    {
        //m_Serializer.Serialize(m_Path, m_File);
    }

    Ref<Scene> AssetPack::LoadScene(const AssetHandle& sceneHandle)
    {
        const auto it = m_File.Index.Scenes.find(sceneHandle);
        if (it == m_File.Index.Scenes.end())
            return nullptr;

        const AssetPackFile::SceneInfo& sceneInfo = it->second;

        FileStreamReader stream(m_Path);
        Ref<Scene> scene = AssetImporter::DeserializeSceneFromAssetPack(stream, sceneInfo);
        scene->Handle = sceneHandle;
        return scene;
    }

    Ref<Asset> AssetPack::LoadAsset(AssetHandle sceneHandle, AssetHandle assetHandle)
    {
        const AssetPackFile::AssetInfo* assetInfo = nullptr;

        bool foundAsset = false;
        if (sceneHandle)
        {
            // Fast(er) path
            auto it = m_File.Index.Scenes.find(sceneHandle);
            if (it != m_File.Index.Scenes.end())
            {
                const AssetPackFile::SceneInfo& sceneInfo = it->second;
                auto assetIt = sceneInfo.Assets.find(assetHandle);
                if (assetIt != sceneInfo.Assets.end())
                {
                    foundAsset = true;
                    assetInfo = &assetIt->second;
                }
            }
        }

        if (!foundAsset)
        {
            // Slow(er) path
            for (const auto& [handle, sceneInfo] : m_File.Index.Scenes)
            {
                auto assetIt = sceneInfo.Assets.find(assetHandle);
                if (assetIt != sceneInfo.Assets.end())
                {
                    assetInfo = &assetIt->second;
                    break;
                }
            }

            if (!assetInfo)
                return nullptr;
        }

        FileStreamReader stream(m_Path);
        Ref<Asset> asset = AssetImporter::DeserializeFromAssetPack(stream, *assetInfo);
        //AL_CORE_VERIFY(asset);
        if (!asset)
            return nullptr;

        asset->Handle = assetHandle;
        return asset;
    }

    bool AssetPack::IsAssetHandleValid(const AssetHandle& assetHandle) const
    {
        return m_AssetHandleIndex.contains(assetHandle);
    }

    bool AssetPack::IsAssetHandleValid(const AssetHandle& sceneHandle, AssetHandle assetHandle) const
    {
        auto sceneIterator = m_File.Index.Scenes.find(sceneHandle);
        if (sceneIterator == m_File.Index.Scenes.end())
            return false;

        const auto& sceneInfo = sceneIterator->second;
        return sceneInfo.Assets.contains(assetHandle);
    }

    Buffer AssetPack::ReadAppBinary()
    {
        FileStreamReader stream(m_Path);
        stream.SetStreamPosition(m_File.Index.PackedAppBinaryOffset);
        Buffer buffer;
        stream.ReadBuffer(buffer);
        AL_CORE_VERIFY(m_File.Index.PackedAppBinarySize == (buffer.Size + sizeof(uint64_t)));
        return buffer;
    }

    uint64_t AssetPack::GetBuildVersion() const
    {
        return m_File.Header.BuildVersion;
    }

    AssetType AssetPack::GetAssetType(AssetHandle sceneHandle, AssetHandle assetHandle) const
    {
        const AssetPackFile::AssetInfo* assetInfo = nullptr;

        bool foundAsset = false;
        if (sceneHandle)
        {
            // Fast(er) path
            auto it = m_File.Index.Scenes.find(sceneHandle);
            if (it != m_File.Index.Scenes.end())
            {
                const AssetPackFile::SceneInfo& sceneInfo = it->second;
                auto assetIt = sceneInfo.Assets.find(assetHandle);
                if (assetIt != sceneInfo.Assets.end())
                {
                    foundAsset = true;
                    assetInfo = &assetIt->second;
                }
            }
        }

        if (!foundAsset)
        {
            // Slow(er) path
            for (const auto& [handle, sceneInfo] : m_File.Index.Scenes)
            {
                auto assetIt = sceneInfo.Assets.find(assetHandle);
                if (assetIt != sceneInfo.Assets.end())
                {
                    assetInfo = &assetIt->second;
                    break;
                }
            }

            if (!assetInfo)
                return AssetType::None;
        }

        return static_cast<AssetType>(assetInfo->Type);
    }

    Ref<AssetPack> AssetPack::CreateFromActiveLibrary(std::atomic<float>& progress)
    {
#define DEBUG_PRINT 1

        // Need to find all scenes and see which assets they use

        AssetPackFile assetPackFile;
        assetPackFile.Header.BuildVersion = Platform::GetCurrentDateTimeU64();

        progress = 0.0f;

        std::unordered_set<AssetHandle> fullAssetList;
        const AssetRegistry& registry = Library::GetEditorAssetManager()->GetAssetRegistry();

        uint32_t sceneCount = 0;
        for (const auto& [handle, metadata] : registry)
        {
            if (metadata.Type == AssetType::Scene)
                sceneCount++;
        }

        float progressIncrement = 0.5f / static_cast<float>(sceneCount);

        // Audio Command Registry
        std::unordered_set<AssetHandle> audioAssets = AudioCommandRegistry::GetAllAssets();
        fullAssetList.insert(audioAssets.begin(), audioAssets.end());

        // Sound Graphs
        std::unordered_set<AssetHandle> soundGraphs = AssetManager::GetAllAssetsWithType<SoundGraphAsset>();
        fullAssetList.insert(soundGraphs.begin(), soundGraphs.end());

        // Audio "files"
        std::unordered_set<AssetHandle> audioFiles = AssetManager::GetAllAssetsWithType<AudioFile>();
        fullAssetList.insert(audioFiles.begin(), audioFiles.end());

        for (const auto& [handle, metadata] : registry)
        {
            if (metadata.Type == AssetType::Scene)
            {
                Ref<Scene> scene = Ref<Scene>::Create("AssetPack", true, false);
                SceneSerializer serializer(scene);
                AL_CORE_TRACE("Deserializing Scene: {}", metadata.FilePath);
                if (serializer.Deserialize(Library::GetAssetDirectory() / metadata.FilePath))
                {
                    std::unordered_set<AssetHandle> sceneAssetList = scene->GetAssetList();
                    AL_CORE_TRACE("  Scene has {} used assets", sceneAssetList.size());

                    std::unordered_set<AssetHandle> sceneAssetListWithoutPrefabs = sceneAssetList;
                    sceneAssetList.insert(audioAssets.begin(), audioAssets.end());
                    sceneAssetList.insert(soundGraphs.begin(), soundGraphs.end());
                    sceneAssetList.insert(audioFiles.begin(), audioFiles.end());

                    AssetPackFile::SceneInfo& sceneInfo = assetPackFile.Index.Scenes[handle];
                    for (AssetHandle assetHandle : sceneAssetList)
                    {
                        AssetPackFile::AssetInfo& assetInfo = sceneInfo.Assets[assetHandle];
                        const auto& assetMetadata = Library::GetEditorAssetManager()->GetMetadata(assetHandle);
                        assetInfo.Type = static_cast<uint16_t>(assetMetadata.Type);
                    }

                    fullAssetList.insert(sceneAssetList.begin(), sceneAssetList.end());
                }
                else
                {
                    AL_CONSOLE_LOG_ERROR("Failed to deserialize Scene: {} ({})", metadata.FilePath, handle);
                }
                progress = progress + progressIncrement;
            }
        }

#if 0
		// Make sure all Prefab-referenced assets are included
		for (AssetHandle handle : fullAssetList)
		{
			const auto& metadata = Project::GetEditorAssetManager()->GetMetadata(handle);
			if (metadata.Type == AssetType::Prefab)
			{
				Ref<Prefab> prefab = AssetManager::GetAsset<Prefab>(handle);
				std::unordered_set<AssetHandle> childPrefabAssetList = prefab->GetAssetList(true);
				fullAssetList.insert(childPrefabAssetList.begin(), childPrefabAssetList.end());
			}
		}
#endif

        AL_CONSOLE_LOG_INFO("Project contains {} used assets", fullAssetList.size());

#if DEBUG_PRINT
        AL_CORE_TRACE("Complete AssetPack:");

        for (AssetHandle handle : fullAssetList)
        {
            const auto& metadata = Library::GetEditorAssetManager()->GetMetadata(handle);
            AL_CORE_TRACE("{}: {} ({})", Utils::AssetTypeToString(metadata.Type), metadata.FilePath, metadata.Handle);
        }
#endif

        Buffer appBinary;

        AssetPackSerializer::Serialize(Library::GetAssetDirectory() / "AssetPack.hap", assetPackFile, appBinary,
                                       progress);
        progress = 1.0f;

        std::unordered_map<AssetHandle, AssetPackFile::AssetInfo> serializedAssets;
        for (auto& [sceneHandle, sceneInfo] : assetPackFile.Index.Scenes)
        {
            for (auto& [assetHandle, assetInfo] : sceneInfo.Assets)
            {
                if (!serializedAssets.contains(assetHandle))
                {
                    serializedAssets[assetHandle] = assetInfo;
                }
            }
        }

        AL_CORE_TRACE_TAG("Asset Pack", "Serialized Assets:");
        for (const auto& [handle, info] : serializedAssets)
        {
            const auto& metadata = Library::GetEditorAssetManager()->GetMetadata(handle);
            AL_CORE_TRACE_TAG("Asset Pack", "{}: {} (offset = {}, size = {})", Utils::AssetTypeToString(metadata.Type),
                              metadata.FilePath, info.PackedOffset, info.PackedSize);
        }

        return nullptr;
    }

    Ref<AssetPack> AssetPack::LoadActiveLibrary()
    {
        return Load(Library::GetAssetDirectory() / "AssetPack.hap");
    }

    Ref<AssetPack> AssetPack::Load(const std::filesystem::path& path)
    {
        Ref<AssetPack> assetPack = Ref<AssetPack>::Create();
        assetPack->m_Path = path;
        bool success = AssetPackSerializer::DeserializeIndex(assetPack->m_Path, assetPack->m_File);
        AL_CORE_VERIFY(success);
        if (!success)
            return nullptr;

        // Populate asset handle index
        const auto& index = assetPack->m_File.Index;
        for (const auto& [sceneHandle, sceneInfo] : index.Scenes)
        {
            assetPack->m_AssetHandleIndex.insert(sceneHandle);
            for (const auto& assetHandle : sceneInfo.Assets | std::views::keys)
            {
                assetPack->m_AssetHandleIndex.insert(assetHandle);
            }
        }

        // Debug log
#ifndef AL_DIST
        {
            AL_CORE_INFO("-----------------------------------------------------");
            AL_CORE_INFO("AssetPack Dump {}", assetPack->m_Path);
            AL_CORE_INFO("-----------------------------------------------------");
            std::unordered_map<AssetType, uint32_t> typeCounts;
            std::unordered_set<AssetHandle> duplicatePreventionSet;
            for (const auto& [sceneHandle, sceneInfo] : index.Scenes)
            {
                AL_CORE_INFO("Scene {}:", sceneHandle);
                for (const auto& [assetHandle, assetInfo] : sceneInfo.Assets)
                {
                    AL_CORE_INFO("  {} - {}", Utils::AssetTypeToString(static_cast<AssetType>(assetInfo.Type)),
                                 assetHandle);

                    if (!duplicatePreventionSet.contains(assetHandle))
                    {
                        duplicatePreventionSet.insert(assetHandle);
                        typeCounts[static_cast<AssetType>(assetInfo.Type)]++;
                    }
                }
            }
            AL_CORE_INFO("-----------------------------------------------------");
            AL_CORE_INFO("Summary:");
            for (const auto& [type, count] : typeCounts)
            {
                AL_CORE_INFO("  {} {}", count, Utils::AssetTypeToString(type));
            }
            AL_CORE_INFO("-----------------------------------------------------");
        }
#endif

        //__debugbreak();
        return assetPack;
    }
}
