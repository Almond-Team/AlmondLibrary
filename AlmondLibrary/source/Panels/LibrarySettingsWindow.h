#pragma once

#include "Almond/Library/Library.h"
#include "Almond/Scene/Scene.h"

#include "Almond/Editor/EditorPanel.h"

namespace Almond {

    class LibrarySettingsWindow : public EditorPanel
    {
    public:
        LibrarySettingsWindow();
        ~LibrarySettingsWindow() = default;

        virtual void OnImGuiRender(bool& isOpen) override;
        virtual void OnLibraryChanged(const Ref<Library>& library) override;

    private:
        void RenderGeneralSettings();
        void RenderRendererSettings();
        void RenderAudioSettings();
        void RenderScriptingSettings();
        void RenderPhysicsSettings();
        void RenderLogSettings();

    private:
        Ref<Library> m_Library;
        AssetHandle m_DefaultScene;
        int32_t m_SelectedLayer = -1;
        char m_NewLayerNameBuffer[255];
    };
}
