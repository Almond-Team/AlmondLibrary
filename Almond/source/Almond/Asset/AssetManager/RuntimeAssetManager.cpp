#include "alpch.h"
#include "RuntimeAssetManager.h"

#include "Almond/Debug/Profiler.h"
#include "Almond/Core/Application.h"
#include "Almond/Core/Timer.h"

#include "Almond/Asset/AssetImporter.h"

namespace Almond
{
	RuntimeAssetManager::RuntimeAssetManager()
	{
		AssetImporter::Init();
	}

	RuntimeAssetManager::~RuntimeAssetManager()
	{
	}

	AssetType RuntimeAssetManager::GetAssetType(AssetHandle assetHandle)
	{
		Ref<Asset> asset = GetAsset(assetHandle);
		if (!asset) return AssetType::None;

		return asset->GetAssetType();
	}

	Ref<Asset> RuntimeAssetManager::GetAsset(AssetHandle assetHandle)
	{
		AL_PROFILE_FUNC();
		AL_SCOPE_PERF("AssetManager::GetAsset");

		if (IsMemoryAsset(assetHandle)) return m_MemoryAssets[assetHandle];

		Ref<Asset> asset = nullptr;
		if (IsAssetLoaded(assetHandle))
		{
			asset = m_LoadedAssets[assetHandle];
		}
		else
		{
			// Needs load
			asset = m_AssetPack->LoadAsset(m_ActiveScene, assetHandle);
			if (!asset) return nullptr;

			m_LoadedAssets[assetHandle] = asset;
		}
		return asset;
	}

	void RuntimeAssetManager::AddMemoryOnlyAsset(Ref<Asset> asset)
	{
		m_MemoryAssets[asset->Handle] = asset;
	}

	bool RuntimeAssetManager::ReloadData(AssetHandle assetHandle)
	{
		Ref<Asset> asset = m_AssetPack->LoadAsset(m_ActiveScene, assetHandle);
		if (asset)
		{
			m_LoadedAssets[assetHandle] = asset;
		}

		return asset;
	}

	bool RuntimeAssetManager::IsAssetHandleValid(AssetHandle assetHandle)
	{
		if (assetHandle == 0) return false;

		return IsMemoryAsset(assetHandle) || (m_AssetPack && m_AssetPack->IsAssetHandleValid(assetHandle));
	}

	bool RuntimeAssetManager::IsMemoryAsset(AssetHandle handle)
	{
		return m_MemoryAssets.contains(handle);
	}

	bool RuntimeAssetManager::IsAssetLoaded(AssetHandle handle)
	{
		return m_LoadedAssets.contains(handle);
	}

	std::unordered_set<AssetHandle> RuntimeAssetManager::GetAllAssetsWithType(AssetType type)
	{
		std::unordered_set<AssetHandle> result;
		AL_CORE_VERIFY(false, "Not implemented");
		return result;
	}

	Ref<Scene> RuntimeAssetManager::LoadScene(AssetHandle handle)
	{
		Ref<Scene> scene = m_AssetPack->LoadScene(handle);
		if (scene)
		{
			m_ActiveScene = handle;
		}

		return scene;
	}
}

