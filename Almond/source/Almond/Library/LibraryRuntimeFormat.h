#pragma once

#include <cstdint>

#include "Almond/Asset/Asset.h"
#include "Almond/Core/UUID.h"
#include "Almond/Physics/PhysicsSettings.h"

namespace Almond
{
    struct LibraryInfo
    {
        struct FileHeader
        {
            const char HEADER[4] = {'A', 'D', 'A', 'T'};
            uint32_t Version = 1;
        };

        struct Audio
        {
            double FileStreamingDurationThreshold;
        };

        FileHeader Header;
        AssetHandle StartScene;
        Audio AudioInfo;
        // Physics
    };
}
