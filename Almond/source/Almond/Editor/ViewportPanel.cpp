#include "alpch.h"
#include "ViewportPanel.h"

#include "Almond/Core/Application.h"
#include "Almond/Core/Input.h"

Almond::ViewportPanel::ViewportPanel() : m_EditorCamera(45.0f, 1280.0f, 720.0f, 0.1f, 1000.0f)
{
    m_Scene = Ref<Scene>::Create("AssetScene", true);

    m_ViewportRenderer = Ref<SceneRenderer>::Create(m_Scene);
    
    m_ViewportRenderer->SetLineWidth(2.0f);
}

Almond::ViewportPanel::ViewportPanel(const Ref<Scene>& scene, const Ref<SceneRenderer>& viewportRenderer)
    : m_EditorCamera(45.0f, 1280.0f, 720.0f, 0.1f, 1000.0f), m_Scene(scene), m_ViewportRenderer(viewportRenderer) 
{
    m_ViewportRenderer->SetLineWidth(2.0f);
}

void Almond::ViewportPanel::OnUpdate(Timestep ts)
{
    if (Input::IsMouseButtonPressed(MouseButton::Right) && !m_StartedRightClickInViewport && m_ViewportPanelFocused && m_ViewportPanelMouseOver)
    {
        m_StartedRightClickInViewport = true;
    }
}

void Almond::ViewportPanel::OnImGuiRender()
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("Viewport");
    {
        m_ViewportPanelMouseOver = ImGui::IsWindowHovered();
        m_ViewportPanelFocused = ImGui::IsWindowFocused();
        
        Application::Get().GetImGuiLayer()->AllowInputEvents(!(m_ViewportPanelMouseOver && Input::IsMouseButtonPressed(MouseButton::Right)));

        const auto viewportOffset = ImGui::GetCursorPos(); // includes tab bar
        const auto viewportSize = ImGui::GetContentRegionAvail();
        m_ViewportRenderer->SetViewportSize(static_cast<uint32_t>(viewportSize.x), static_cast<uint32_t>(viewportSize.y));
        m_Scene->SetViewportSize(static_cast<uint32_t>(viewportSize.x), static_cast<uint32_t>(viewportSize.y));

        m_EditorCamera.SetViewportSize(static_cast<uint32_t>(viewportSize.x), static_cast<uint32_t>(viewportSize.y));

        // Render viewport image
        UI::Image(m_ViewportRenderer->GetFinalPassImage(), viewportSize, { 0, 1 }, { 1, 0 });

        const auto windowSize = ImGui::GetWindowSize();
        ImVec2 minBound = ImGui::GetWindowPos();

        // NOTE(Peter): This currently just subtracts 0 because I removed the toolbar window, but I'll keep it in just in case
        minBound.x -= viewportOffset.x;
        minBound.y -= viewportOffset.y;

        ImVec2 maxBound = { minBound.x + windowSize.x, minBound.y + windowSize.y };
        m_ViewportBounds[0] = { minBound.x, minBound.y };
        m_ViewportBounds[1] = { maxBound.x, maxBound.y };
			
        m_AllowViewportCameraEvents = (ImGui::IsMouseHoveringRect(minBound, maxBound) && m_ViewportPanelFocused) || m_StartedRightClickInViewport;
    }
    ImGui::End();
    ImGui::PopStyleVar();
}
