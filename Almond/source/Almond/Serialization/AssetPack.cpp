#include "alpch.h"
#include "AssetPack.h"

namespace Almond
{
    AssetPack::AssetPack(const std::filesystem::path& path)
        : m_Path(path)
    {
    }

    void AssetPack::AddAsset(Ref<Asset> asset)
    {
        if (!asset) return;
        AL_CORE_ASSERT(asset);

        const AssetHandle handle = asset->Handle;

        auto& assetMap = m_File.Index.Assets;
        if (assetMap.contains(handle))
        {
            AL_CORE_WARN_TAG("AssetPack", "Asset already present in asset pack");
            return;
        }

        AssetPackFile::AssetInfo& info = assetMap[handle];
        info.Type = static_cast<uint16_t>(asset->GetAssetType());
    }

    void AssetPack::Serialize()
    {
        m_Serializer.Serialize(m_Path, m_File);
    }
}