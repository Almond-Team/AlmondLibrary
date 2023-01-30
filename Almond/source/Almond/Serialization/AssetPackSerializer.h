#pragma once

#include "AssetPackFile.h"

namespace Almond
{
    class AssetPackSerializer
    {
    public:
        void Serialize(const std::filesystem::path& path, AssetPackFile& file);
        
    private:
        uint64_t CalculateIndexTableSize(const AssetPackFile& file);
    };

}
