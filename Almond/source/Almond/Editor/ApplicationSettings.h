#pragma once

namespace Almond
{
    struct ApplicationSettings
    {
        //---------- Scripting ------------
        bool ShowHiddenFields = false;
        
        //---------- Content Browser ------------
        bool ContentBrowserShowAssetTypes = true;
        int ContentBrowserThumbnailSize = 128;
		
        //---------- Almond Library ------------
        bool AdvancedMode = false;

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
