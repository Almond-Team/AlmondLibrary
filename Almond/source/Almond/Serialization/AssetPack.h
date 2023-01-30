#pragma once

#include <filesystem>
#include <map>

#include "Almond/Core/UUID.h"
#include "Almond/Asset/Asset.h"

#include "AssetPackSerializer.h"

namespace Almond
{
    class AssetPack
    {		
    public:
        AssetPack(const std::filesystem::path& path);

        void AddAsset(Ref<Asset> asset);

        void Serialize();
    private:
        std::filesystem::path m_Path;
        AssetPackFile m_File;

        AssetPackSerializer m_Serializer;
    };
}
