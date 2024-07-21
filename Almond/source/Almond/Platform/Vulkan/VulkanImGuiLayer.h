#pragma once

#include "Almond/ImGui/ImGuiLayer.h"
#include "Almond/Renderer/RenderCommandBuffer.h"

namespace Almond
{
    class VulkanImGuiLayer : public ImGuiLayer
    {
    public:
        VulkanImGuiLayer();
        VulkanImGuiLayer(const std::string& name);
        ~VulkanImGuiLayer() override;

        void Begin() override;
        void End() override;

        void OnAttach() override;
        void OnDetach() override;
        void OnImGuiRender() override;

    private:
        Ref<RenderCommandBuffer> m_RenderCommandBuffer;
        float m_Time = 0.0f;
    };
}
