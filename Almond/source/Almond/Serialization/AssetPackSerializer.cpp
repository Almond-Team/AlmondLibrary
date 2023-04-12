#include "alpch.h"
#include "AssetPackSerializer.h"
#include "Almond/Asset/AssetImporter.h"

#include "Almond/Serialization/FileStream.h"

#include <filesystem>
#include <fstream>
#include <ranges>
#include <unordered_set>

namespace Almond
{
    static void CreateDirectoriesIfNeeded(const std::filesystem::path& path)
    {
        const std::filesystem::path directory = path.parent_path();
        if (!std::filesystem::exists(directory))
        {
            std::filesystem::create_directories(directory);
        }
    }

    void AssetPackSerializer::Serialize(const std::filesystem::path& path, AssetPackFile& file, std::atomic<float>& progress)
	{
		// Print Info
		AL_CORE_TRACE("Serializing AssetPack to {}", path.string());
		AL_CORE_TRACE("  {} scenes", file.Index.Scenes.size());
		uint32_t assetCount = 0;
		for (const auto& sceneInfo : file.Index.Scenes | std::views::values)
		{
			assetCount += sceneInfo.Assets.size();
		}
		AL_CORE_TRACE("  {} assets (including duplicates)", assetCount);

		FileStreamWriter serializer(path);

		serializer.WriteRaw<AssetPackFile::FileHeader>(file.Header);

		// ===============
		// Write index
		// ===============
		// Write dummy data for index (come back later to fill in)
		const uint64_t indexPos = serializer.GetStreamPosition();
		const uint64_t indexTableSize = CalculateIndexTableSize(file);
		serializer.WriteZero(indexTableSize);

		std::unordered_map<AssetHandle, AssetSerializationInfo> serializedAssets;

		const float progressIncrement = 0.4f / static_cast<float>(file.Index.Scenes.size());

		// Write asset data + fill in offset + size
		for (auto& [sceneHandle, sceneInfo] : file.Index.Scenes)
		{
			// Serialize Scene
			AssetSerializationInfo serializationInfo;
			AssetImporter::SerializeToAssetPack(sceneHandle, serializer, serializationInfo);
			file.Index.Scenes[sceneHandle].PackedOffset = serializationInfo.Offset;
			file.Index.Scenes[sceneHandle].PackedSize = serializationInfo.Size;

			// Serialize Assets
			for (const auto& assetHandle : sceneInfo.Assets | std::views::keys)
			{
				if (serializedAssets.contains(assetHandle))
				{
					// Has already been serialized
					serializationInfo = serializedAssets.at(assetHandle);
					file.Index.Scenes[sceneHandle].Assets[assetHandle].PackedOffset = serializationInfo.Offset;
					file.Index.Scenes[sceneHandle].Assets[assetHandle].PackedSize = serializationInfo.Size;
				}
				else
				{
					// Serialize asset
					AssetImporter::SerializeToAssetPack(assetHandle, serializer, serializationInfo);
					file.Index.Scenes[sceneHandle].Assets[assetHandle].PackedOffset = serializationInfo.Offset;
					file.Index.Scenes[sceneHandle].Assets[assetHandle].PackedSize = serializationInfo.Size;
					serializedAssets[assetHandle] = serializationInfo;
				}
			}

			progress = progress + progressIncrement;
		}

		AL_CORE_TRACE("Serialized {} assets into AssetPack", serializedAssets.size());

		serializer.SetStreamPosition(indexPos);

		uint64_t begin = indexPos;
		serializer.WriteRaw<uint32_t>(static_cast<uint32_t>(file.Index.Scenes.size())); // Write scene map size
		for (auto& [sceneHandle, sceneInfo] : file.Index.Scenes)
		{
			serializer.WriteRaw<uint64_t>(sceneHandle);
			serializer.WriteRaw<uint64_t>(sceneInfo.PackedOffset);
			serializer.WriteRaw<uint64_t>(sceneInfo.PackedSize);
			serializer.WriteRaw<uint16_t>(sceneInfo.Flags);

			serializer.WriteMap(file.Index.Scenes[sceneHandle].Assets);
		}

		progress = progress + 0.1f;
	}

	bool AssetPackSerializer::DeserializeIndex(const std::filesystem::path& path, AssetPackFile& file)
	{
		// Print Info
		AL_CORE_TRACE("Deserializing AssetPack from {}", path.string());

		FileStreamReader stream(path);
		if (!stream.IsStreamGood()) return false;

		stream.ReadRaw<AssetPackFile::FileHeader>(file.Header);
		const bool validHeader = memcmp(file.Header.HEADER, "ALAP", 4) == 0;
		AL_CORE_ASSERT(validHeader);
		if (!validHeader) return false;

		uint32_t sceneCount = 0;
		stream.ReadRaw<uint32_t>(sceneCount); // Read scene map size
		for (uint32_t i = 0; i < sceneCount; i++)
		{
			uint64_t sceneHandle = 0;
			stream.ReadRaw<uint64_t>(sceneHandle);

			AssetPackFile::SceneInfo& sceneInfo = file.Index.Scenes[sceneHandle];
			stream.ReadRaw<uint64_t>(sceneInfo.PackedOffset);
			stream.ReadRaw<uint64_t>(sceneInfo.PackedSize);
			stream.ReadRaw<uint16_t>(sceneInfo.Flags);

			stream.ReadMap(sceneInfo.Assets);
		}

		AL_CORE_TRACE("Deserialized index with {} scenes from AssetPack", sceneCount);
		return true;
	}

	uint64_t AssetPackSerializer::CalculateIndexTableSize(const AssetPackFile& file)
	{
		constexpr uint64_t appInfoSize = sizeof(uint64_t) * 2;
		const uint64_t sceneMapSize = sizeof(uint32_t) + (sizeof(AssetHandle) + sizeof(uint64_t) * 2 + sizeof(uint16_t)) * file.Index.Scenes.size();
		uint64_t assetMapSize = 0;
		for (const auto& sceneInfo : file.Index.Scenes | std::views::values)
		{
			assetMapSize += sizeof(uint32_t) + (sizeof(AssetHandle) + sizeof(AssetPackFile::AssetInfo)) * sceneInfo.Assets.size();
		}

		return appInfoSize + sceneMapSize + assetMapSize;
	}
}