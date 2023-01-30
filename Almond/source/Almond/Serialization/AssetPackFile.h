#pragma once

#include <map>

#include "Almond/Asset/Asset.h"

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

        struct IndexTable
        {
            std::map<AssetHandle, AssetInfo> Assets;
            std::map<uint32_t, AssetInfo> Resources;
        };

        struct FileHeader
        {
            const char HEADER[4] = {'H','Z','A','P'};
            uint32_t Version = 1;
            uint32_t AssetCount, ResourceCount;
            // other metadata?
        };

        FileHeader Header;
        IndexTable Index;
    };
}
