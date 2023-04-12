#pragma once

#include "Almond/Scene/Scene.h"
#include "EditorPanel.h"

namespace Almond
{
    class ECSDebugPanel : public EditorPanel
    {
    public:
        ECSDebugPanel(const Ref<Scene>& context);
        ~ECSDebugPanel();

        virtual void OnImGuiRender(bool& open) override;

        virtual void SetSceneContext(const Ref<Scene>& context) { m_Context = context; }
        
    private:
        Ref<Scene> m_Context;
    };
}
