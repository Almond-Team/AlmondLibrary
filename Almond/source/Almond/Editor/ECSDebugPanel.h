#pragma once

#include "Almond/Scene/Scene.h"
#include "SelectionManager.h"

#include "EditorPanel.h"

namespace Almond
{
    class ECSDebugPanel : public EditorPanel
    {
    public:
        ECSDebugPanel(const Ref<Scene>& context);
        ~ECSDebugPanel() override;

        void OnImGuiRender(bool& open) override;

        void SetSceneContext(const Ref<Scene>& context) override { m_Context = context; }

    private:
        Ref<Scene> m_Context;
    };
}
