#pragma once

#include "Almond/Asset/AssetSerializer.h"

namespace Almond
{
    class SoundGraphAsset;
    class SoundGraphCache;

    class SoundGraphGraphSerializer : public AssetSerializer
    {
    public:
        SoundGraphGraphSerializer();
        ~SoundGraphGraphSerializer();

        void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

        bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                  AssetSerializationInfo& outInfo) const override;
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream,
                                            const AssetPackFile::AssetInfo& assetInfo) const override;

    private:
        std::string SerializeToYAML(Ref<SoundGraphAsset> soundGraphAsset) const;
        bool DeserializeFromYAML(const std::string& yamlString, Ref<SoundGraphAsset>& soundGraphAsset) const;
        Scope<SoundGraphCache> m_Cache;
    };
}
