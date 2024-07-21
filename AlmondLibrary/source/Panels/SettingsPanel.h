#pragma once

#include "Almond/Editor/EditorPanel.h"
#include <filesystem>

namespace Almond
{
    struct SettingsPage
    {
        using PageRenderFunction = std::function<void()>;

        const char* Name;
        PageRenderFunction RenderFunction;
    };

    class SettingsPanel : public EditorPanel
    {
    public:
        SettingsPanel();
        ~SettingsPanel() override;

        void SetExternalPrograms(const std::unordered_map<std::string, std::filesystem::path>& programs);
        void AddExternalProgram(std::string name, std::filesystem::path path);
        void AddExternalPrograms(const std::unordered_map<std::string, std::filesystem::path>& programs);

        void OnImGuiRender(bool& isOpen) override;

    private:
        void DrawPageList();

        void DrawRendererPage();
        void DrawExternalProgramsPage();
        void DrawAlmondLibraryPage();

        uint32_t m_CurrentPage = 0;
        std::vector<SettingsPage> m_Pages;
    };
}
