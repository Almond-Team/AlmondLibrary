#pragma once
#include <filesystem>

namespace Almond
{
    struct ApplicationSettings
    {
        //---------- Content Browser ------------
        bool ContentBrowserShowAssetTypes = true;
        int ContentBrowserThumbnailSize = 128;

        //---------- External Programs ------------
        std::unordered_map<std::string, std::filesystem::path> ExternalPrograms{};

        static ApplicationSettings& Get();
    };

    class ApplicationSettingsSerializer
    {
    public:
        static void Init();

        static void LoadSettings();
        static void SaveSettings();
    };

}
