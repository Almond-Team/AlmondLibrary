#pragma once

#include "EditorCamera.h"
#include "Almond/Scene/Scene.h"
#include "Almond/Renderer/SceneRenderer.h"
#include "Almond/ImGui/ImGui.h"
#include <glm/glm.hpp>

namespace Almond
{
    class ViewportPanel
    {
    public:
        ViewportPanel();
        ViewportPanel(const Ref<Scene>& scene, const Ref<SceneRenderer>& viewportRenderer);
        
        ~ViewportPanel() {}

        void OnUpdate(Timestep ts);
        void OnImGuiRender();

    private:
        EditorCamera m_EditorCamera;
        glm::vec2 m_ViewportSize = { 0.0f, 0.0f };
        glm::vec2 m_ViewportBounds[2]{};
        Ref<Scene> m_Scene;
        Ref<SceneRenderer> m_ViewportRenderer;
        
        bool m_ViewportPanelMouseOver = false;
        bool m_ViewportPanelFocused = false;
        bool m_AllowViewportCameraEvents = false;
        bool m_StartedRightClickInViewport = false;
    };
}
