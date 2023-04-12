#pragma once

#include "Almond/Editor/EditorPanel.h"

namespace Almond
{

    class PhysicsCapturesPanel : public EditorPanel
    {
    public:
        virtual void OnImGuiRender(bool& isOpen) override;

    };
}