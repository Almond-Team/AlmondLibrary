#pragma once

#include "Almond/Editor/EditorPanel.h"

namespace Almond
{
    class AssetManagerPanel : public EditorPanel
    {
    public:
        AssetManagerPanel() = default;
        ~AssetManagerPanel() override = default;

        void OnImGuiRender(bool& isOpen) override;
    };
}
