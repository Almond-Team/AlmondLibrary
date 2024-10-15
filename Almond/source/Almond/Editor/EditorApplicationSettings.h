#pragma once

namespace Almond
{
    struct EditorApplicationSettings
    {
        //---------- Content Browser ------------
        bool ContentBrowserShowAssetTypes = true;
        int ContentBrowserThumbnailSize = 128;

        //---------- Almond Library ------------
        bool AdvancedMode = false;
        bool HighlightUnsetMeshes = true;
        float TranslationSnapValue = 0.5f;
        float RotationSnapValue = 45.0f;
        float ScaleSnapValue = 0.5f;

        //---------- External Programs ------------
        std::unordered_map<std::string, std::filesystem::path> ExternalPrograms{};

        static EditorApplicationSettings& Get();
    };

    class EditorApplicationSettingsSerializer
    {
    public:
        static void Init();

        static void LoadSettings();
        static void SaveSettings();
    };
}
