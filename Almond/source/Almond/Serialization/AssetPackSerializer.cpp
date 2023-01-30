#include "alpch.h"
#include "AssetPackSerializer.h"

#include <filesystem>
#include <fstream>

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

    void AssetPackSerializer::Serialize(const std::filesystem::path& path, AssetPackFile& file)
    {
        auto& assetMap = file.Index.Assets;
        const auto& resourceMap = file.Index.Resources;

        file.Header.AssetCount = static_cast<uint32_t>(assetMap.size());
        file.Header.ResourceCount = static_cast<uint32_t>(resourceMap.size());

        CreateDirectoriesIfNeeded(path);

        std::ofstream stream(path);
        stream.write(reinterpret_cast<char*>(&file.Header), sizeof(AssetPackFile::FileHeader));

        uint64_t packedAssetOffset = sizeof(AssetPackFile::FileHeader) + CalculateIndexTableSize(file);
        for (auto& [handle, info] : assetMap)
        {
            info.PackedOffset = packedAssetOffset;
            info.PackedSize = 12;// AssetSerializer::CalculatePackedSizeRequirements(handle);
            info.Flags = 0;

            stream.write((char*)&handle, sizeof(AssetHandle));
            stream.write(reinterpret_cast<char*>(&info), sizeof(AssetPackFile::AssetInfo));

            packedAssetOffset += info.PackedSize;
        }

        stream.close();
    }

    uint64_t AssetPackSerializer::CalculateIndexTableSize(const AssetPackFile& file)
    {
        const uint64_t assetMapSize = (sizeof(AssetHandle) + sizeof(AssetPackFile::AssetInfo)) * file.Index.Assets.size();
        const uint64_t resourceMapSize = (sizeof(uint32_t) + sizeof(AssetPackFile::AssetInfo)) * file.Index.Resources.size();
        return assetMapSize + resourceMapSize;
    }

}