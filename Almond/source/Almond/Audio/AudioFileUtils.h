#pragma once

#include "Almond/Asset/Asset.h"
#include "Almond/Asset/AssetMetadata.h"

#include <optional>

namespace Almond::AudioFileUtils
{
    struct AudioFileInfo
    {
        double Duration;
        uint32_t SamplingRate;
        uint16_t BitDepth;
        uint16_t NumChannels;
        uint64_t FileSize;
    };

    std::optional<AudioFileInfo> GetFileInfo(const AssetMetadata& metadata);
    std::optional<AudioFileInfo> GetFileInfo(const char* filepath);

    std::string ChannelsToLayoutString(uint16_t numChannels);
}
