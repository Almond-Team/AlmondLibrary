#pragma once

#include "Almond/Asset/Asset.h"
#include "Almond/Asset/AssetSerializer.h"

#include "Almond/Serialization/AssetPack.h"
#include "Almond/Serialization/AssetPackFile.h"
#include "Almond/Serialization/FileStream.h"

namespace Almond
{
    class MeshRuntimeSerializer
    {
    public:
        bool SerializeToAssetPack(const AssetHandle& handle, FileStreamWriter& stream, AssetSerializationInfo& outInfo);
        Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream, const AssetPackFile::AssetInfo& assetInfo);
    };
}
