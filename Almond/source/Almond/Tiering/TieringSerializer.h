#pragma once

#include "Almond/Library/TieringSettings.h"

#include <filesystem>

namespace Almond
{
    class TieringSerializer
    {
    public:
        static void Serialize(const Tiering::TieringSettings& tieringSettings, const std::filesystem::path& filepath);
        static bool Deserialize(Tiering::TieringSettings& outTieringSettings, const std::filesystem::path& filepath);
    };
}
