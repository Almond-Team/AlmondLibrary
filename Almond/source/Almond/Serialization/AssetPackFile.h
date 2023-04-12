#pragma once

#include <map>

namespace Almond
{
    struct AssetPackFile
    {
        struct AssetInfo
        {
            uint64_t PackedOffset;
            uint64_t PackedSize;
            uint16_t Type;
            uint16_t Flags; // compressed type, etc.
        };
		
        struct SceneInfo
        {
            uint64_t PackedOffset = 0;
            uint64_t PackedSize = 0;
            uint16_t Flags = 0; // compressed type, etc.
            std::map<uint64_t, AssetInfo> Assets; // AssetHandle->AssetInfo
        };

        struct IndexTable
        {
            std::map<uint64_t, SceneInfo> Scenes; // AssetHandle->SceneInfo
        };

        struct FileHeader
        {
            const char HEADER[4] = {'A','L','A','P'};
            uint32_t Version = 2;
            uint64_t BuildVersion = 0; // Usually date/time format (eg. 202210061535)
        };

        FileHeader Header;
        IndexTable Index;
    };
}
