#include "alpch.h"
#include "AssetManager.h"

#include "Almond/Renderer/Mesh.h"
#include "Almond/Renderer/SceneRenderer.h"
#include "Almond/ImGui/ImGui.h"

#include "yaml-cpp/yaml.h"

#include <filesystem>
#include <ranges>

#include "AssetExtensions.h"

namespace Almond
{
	static AssetMetadata s_NullMetadata;

	void AssetManager::Init()
	{
		AssetImporter::Init();

		LoadAssetRegistry();
		FileSystem::SetChangeCallback(OnFileSystemChanged);
		ReloadAssets();
	}

	void AssetManager::SetAssetChangeCallback(const AssetsChangeEventFn& callback)
	{
		s_AssetsChangeCallback = callback;
	}

	void AssetManager::Shutdown()
	{
		WriteRegistryToFile();

		s_MemoryAssets.clear();
		s_AssetRegistry.Clear();
		s_LoadedAssets.clear();
	}

	void AssetManager::OnFileSystemChanged(const std::vector<FileSystemChangedEvent>& events)
	{
		// Process all events before the refreshing the Content Browser
		for (const auto& e : events)
		{
			if (!e.IsDirectory)
			{
				switch (e.Action)
				{
					case FileSystemAction::Modified:
					{
						// TODO(Peter): This doesn't seem to work properly with MeshAssets.
						//				It reads in the new mesh data, but doesn't update the Mesh instances...
						//				This might be an issue with Refs but I'm not sure
						const AssetHandle handle = GetAssetHandleFromFilePath(e.FilePath);
						const auto& metadata = GetMetadata(handle);

						// FIXME(Peter): This prevents the engine from crashing due to prefabs being modified on disk. This isn't the correct fix, since the issue is that we try to call mono functions from the watcher thread
						//					but this does work for now. This fix will 100% cause issues at some point in the future, but until Yan does the multi-threading pass of the engine, this will have to do.
						if (metadata.Type == AssetType::Prefab) break;

						if (metadata.IsValid() && metadata.IsDataLoaded)
						{
							ReloadData(handle);
						}
						break;
					}
					case FileSystemAction::Rename:
					{
						const AssetType previousType = GetAssetTypeFromPath(e.OldName);
						const AssetType newType = GetAssetTypeFromPath(e.FilePath);

						if (previousType == AssetType::None && newType != AssetType::None)
						{
							ImportAsset(e.FilePath);
						}
						else
						{
							OnAssetRenamed(GetAssetHandleFromFilePath(e.FilePath.parent_path() / e.OldName), e.FilePath);
						}
						break;
					}
					case FileSystemAction::Delete:
					{
						OnAssetDeleted(GetAssetHandleFromFilePath(e.FilePath));
						break;
					}
				}
			}
		}

		s_AssetsChangeCallback(events);
	}

	AssetMetadata& AssetManager::GetMetadataInternal(AssetHandle handle)
	{
		if (s_AssetRegistry.Contains(handle)) return s_AssetRegistry[handle];

		return s_NullMetadata; // make sure to check return value before you go changing it!
	}

	const AssetMetadata& AssetManager::GetMetadata(AssetHandle handle)
	{
		if (s_AssetRegistry.Contains(handle)) return s_AssetRegistry[handle];

		return s_NullMetadata;
	}

	const AssetMetadata& AssetManager::GetMetadata(const std::filesystem::path& filepath)
	{
		const auto relativePath = GetRelativePath(filepath);

		for (auto& metadata : s_AssetRegistry | std::views::values)
		{
			if (metadata.FilePath == relativePath) return metadata;
		}

		return s_NullMetadata;
	}

	std::filesystem::path AssetManager::GetRelativePath(const std::filesystem::path& filepath)
	{
		std::filesystem::path relativePath = filepath.lexically_normal();
		std::string temp = filepath.string();
		if (temp.find(Library::GetAssetDirectory().string()) != std::string::npos)
		{
			relativePath = std::filesystem::relative(filepath, Library::GetAssetDirectory());
			if (relativePath.empty())
			{
				relativePath = filepath.lexically_normal();
			}
		}
		return relativePath;
	}

	AssetHandle AssetManager::GetAssetHandleFromFilePath(const std::filesystem::path& filepath)
	{
		return GetMetadata(filepath).Handle;
	}

	void AssetManager::OnAssetRenamed(const AssetHandle& assetHandle, const std::filesystem::path& newFilePath)
	{
		AssetMetadata metadata = GetMetadata(assetHandle);
		if (!metadata.IsValid()) return;

		metadata.FilePath = GetRelativePath(newFilePath);
		WriteRegistryToFile();
	}

	void AssetManager::OnAssetDeleted(const AssetHandle& assetHandle)
	{
		const AssetMetadata metadata = GetMetadata(assetHandle);
		if (!metadata.IsValid()) return;

		s_AssetRegistry.Remove(assetHandle);
		s_LoadedAssets.erase(assetHandle);
		WriteRegistryToFile();
	}

	AssetType AssetManager::GetAssetTypeFromExtension(const std::string& extension)
	{
		const std::string ext = Utils::String::ToLowerCopy(extension);
		if (!s_AssetExtensionMap.contains(ext)) return AssetType::None;

		return s_AssetExtensionMap.at(ext.c_str());
	}

	AssetType AssetManager::GetAssetTypeFromPath(const std::filesystem::path& path)
	{
		return GetAssetTypeFromExtension(path.extension().string());
	}

	void AssetManager::LoadAssetRegistry()
	{
		AL_CORE_INFO("[AssetManager] Loading Asset Registry");

		const auto& assetRegistryPath = Library::GetAssetRegistryPath();
		if (!FileSystem::Exists(assetRegistryPath)) return;
		 
		std::ifstream stream(assetRegistryPath);
		AL_CORE_ASSERT(stream);
		std::stringstream strStream;
		strStream << stream.rdbuf();

		YAML::Node data = YAML::Load(strStream.str());
		auto handles = data["Assets"];
		if (!handles)
		{
			AL_CORE_ERROR("[AssetManager] Asset Registry appears to be corrupted!");
			AL_CORE_VERIFY(false);
			return;
		}

		for (auto entry : handles)
		{
			std::string filepath = entry["FilePath"].as<std::string>();

			AssetMetadata metadata;
			metadata.Handle = entry["Handle"].as<uint64_t>();
			metadata.FilePath = filepath;
			metadata.Type = (AssetType)Utils::AssetTypeFromString(entry["Type"].as<std::string>());

			if (metadata.Type == AssetType::None) continue;

			if (!FileSystem::Exists(AssetManager::GetFileSystemPath(metadata)))
			{
				AL_CORE_WARN("[AssetManager] Missing asset '{0}' detected in registry file, trying to locate...", metadata.FilePath);

				std::string mostLikelyCandidate;
				uint32_t bestScore = 0;

				for (auto& pathEntry : std::filesystem::recursive_directory_iterator(Library::GetAssetDirectory()))
				{
					const std::filesystem::path& path = pathEntry.path();

					if (path.filename() != metadata.FilePath.filename()) continue;

					if (bestScore > 0)
					{
						AL_CORE_WARN("[AssetManager] Multiple candidates found...");
					}

					std::vector<std::string> candiateParts = Utils::SplitString(path.string(), "/\\");

					uint32_t score = 0;
					for (const auto& part : candiateParts)
					{
						if (filepath.find(part) != std::string::npos)
						{
							score++;
						}
					}

					AL_CORE_WARN("'{0}' has a score of {1}, best score is {2}", path.string(), score, bestScore);

					if (bestScore > 0 && score == bestScore)
					{
						// TODO: How do we handle this?
						// Probably prompt the user at this point?
					}

					if (score <= bestScore) continue;

					bestScore = score;
					mostLikelyCandidate = path.string();
				}

				if (mostLikelyCandidate.empty() && bestScore == 0)
				{
					AL_CORE_ERROR("[AssetManager] Failed to locate a potential match for '{0}'", metadata.FilePath);
					continue;
				}

				std::ranges::replace(mostLikelyCandidate, '\\', '/');
				metadata.FilePath = std::filesystem::relative(mostLikelyCandidate, Library::GetActive()->GetAssetDirectory());
				AL_CORE_WARN("[AssetManager] Found most likely match '{0}'", metadata.FilePath);
			}

			if (metadata.Handle == 0)
			{
				AL_CORE_WARN("[AssetManager] AssetHandle for {0} is 0, this shouldn't happen.", metadata.FilePath);
				continue;
			}

			s_AssetRegistry[metadata.Handle] = metadata;
		}

		AL_CORE_INFO("[AssetManager] Loaded {0} asset entries", s_AssetRegistry.Count());
	}

	AssetHandle AssetManager::ImportAsset(const std::filesystem::path& filepath)
	{
		const std::filesystem::path path = GetRelativePath(filepath);

		if(auto& metadata = GetMetadata(path); metadata.IsValid()) return metadata.Handle;

		const AssetType type = GetAssetTypeFromPath(path);
		if (type == AssetType::None) return 0;

		AssetMetadata metadata;
		metadata.Handle = AssetHandle();
		metadata.FilePath = path;
		metadata.Type = type;
		s_AssetRegistry[metadata.Handle] = metadata;

		return metadata.Handle;
	}

	bool AssetManager::ReloadData(AssetHandle assetHandle)
	{
		auto& metadata = GetMetadataInternal(assetHandle);
		if (!metadata.IsValid())
		{
			AL_CORE_ERROR("Trying to reload invalid asset");
			return false;
		}

		if (!metadata.IsDataLoaded)
		{
			AL_CORE_WARN("Trying to reload asset that was never loaded");

			Ref<Asset> asset;
			metadata.IsDataLoaded = AssetImporter::TryLoadData(metadata, asset);
			return metadata.IsDataLoaded;
		}

		AL_CORE_ASSERT(s_LoadedAssets.contains(assetHandle));
		Ref<Asset>& asset = s_LoadedAssets.at(assetHandle);
		metadata.IsDataLoaded = AssetImporter::TryLoadData(metadata, asset);
		return metadata.IsDataLoaded;
	}

	void AssetManager::ProcessDirectory(const std::filesystem::path& directoryPath)
	{
<<<<<<< HEAD
		for (const auto& entry : std::filesystem::directory_iterator(directoryPath))
=======
		for (auto entry : std::filesystem::directory_iterator(directoryPath))
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
		{
			if (entry.is_directory())
			{
				ProcessDirectory(entry.path());
			}
			else
			{
				ImportAsset(entry.path());
			}
		}
	}

	void AssetManager::ReloadAssets()
	{
		ProcessDirectory(Library::GetAssetDirectory().string());
		WriteRegistryToFile();
	}

	void AssetManager::WriteRegistryToFile()
	{
		// Sort assets by UUID to make project managment easier
		struct AssetRegistryEntry
		{
			std::string FilePath;
			AssetType Type;
		};
		std::map<UUID, AssetRegistryEntry> sortedMap;
		for (auto& metadata : s_AssetRegistry | std::views::values)
		{
			if (!FileSystem::Exists(GetFileSystemPath(metadata))) continue;

			if (metadata.IsMemoryAsset) continue;

			std::string pathToSerialize = metadata.FilePath.string();
			// NOTE(Yan): if Windows
			std::ranges::replace(pathToSerialize, '\\', '/');
			sortedMap[metadata.Handle] = { pathToSerialize, metadata.Type };
		}

		AL_CORE_INFO("[AssetManager] serializing asset registry with {0} entries", sortedMap.size());

		YAML::Emitter out;
		out << YAML::BeginMap;

		out << YAML::Key << "Assets" << YAML::BeginSeq;
		for (auto& [handle, entry] : sortedMap)
		{
			out << YAML::BeginMap;
			out << YAML::Key << "Handle" << YAML::Value << handle;
			out << YAML::Key << "FilePath" << YAML::Value << entry.FilePath;
			out << YAML::Key << "Type" << YAML::Value << Utils::AssetTypeToString(entry.Type);
			out << YAML::EndMap;
		}
		out << YAML::EndSeq;
		out << YAML::EndMap;

		FileSystem::SkipNextFileSystemChange();

		const std::string& assetRegistryPath = Library::GetAssetRegistryPath().string();
		std::ofstream fout(assetRegistryPath);
		fout << out.c_str();
	}

	std::unordered_map<AssetHandle, Ref<Asset>> AssetManager::s_LoadedAssets;
	std::unordered_map<AssetHandle, Ref<Asset>> AssetManager::s_MemoryAssets;

	AssetManager::AssetsChangeEventFn AssetManager::s_AssetsChangeCallback;
}