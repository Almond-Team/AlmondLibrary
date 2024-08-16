#pragma once

#include "Almond/Renderer/Image/Image.h"
#include "Almond/Asset/Asset.h"

#include "ThumbnailGenerator.h"

namespace Almond
{
    class ThumbnailCache : public RefCounted
    {
    public:
        ThumbnailCache();
        ~ThumbnailCache() override;

        bool HasThumbnail(const AssetHandle& assetHandle);
        uint64_t GetThumbnailTimestamp(const AssetHandle& assetHandle);
        uint64_t GetAssetTimestamp(const AssetHandle& assetHandle);
        bool IsThumbnailCurrent(const AssetHandle& assetHandle);
        Ref<Image2D> GetThumbnailImage(const AssetHandle& assetHandle);
        void SetThumbnailImage(const AssetHandle& assetHandle, const Ref<Image2D>& image, uint64_t timestamp);

        void Clear();

    private:
        bool LoadFromDiskToMemoryCache(const AssetHandle& assetHandle);
        uint64_t ReadTimestampFromDisk(const AssetHandle& assetHandle);
        void WriteThumbnailFile(const AssetHandle& assetHandle, const Ref<Image2D>& image, uint64_t lastWriteTime);
        std::map<AssetHandle, ThumbnailImage> m_ThumbnailImages;

        struct ThumbnailFileHeader
        {
            const char HEADER[4] = {'A', 'L', 'T', 'N'};
            uint16_t Format = 0; // unused
            uint16_t Version = 0; // unused
            uint16_t Width = 0;
            uint16_t Height = 0;
            uint32_t Padding = 0;
            uint64_t LastWriteTime = 0;
            // ImageDataBuffer
        };
    };
}

/*

<AssetHandle>.thumbnail

HEADER
  ALTN - 4 byte magic const
  Format - 2 bytes (compressed? what format?)
  Version - 2 bytes
  Width - 2, Height - 2
  Timestamp - 8 bytes
  ImgDataSize - 8 bytes
  ImgData - variable
*/
