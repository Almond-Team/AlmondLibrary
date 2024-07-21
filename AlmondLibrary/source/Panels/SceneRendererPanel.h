#pragma once

#include "Almond/Editor/EditorPanel.h"
#include "Almond/Renderer/SceneRenderer.h"

namespace Almond
{
    class SceneRendererPanel : public EditorPanel
    {
    public:
        SceneRendererPanel() = default;
        ~SceneRendererPanel() override = default;

        void SetContext(const Ref<SceneRenderer>& context) { m_Context = context; }
        void OnImGuiRender(bool& isOpen) override;

    private:
        Ref<SceneRenderer> m_Context;
    };
}
