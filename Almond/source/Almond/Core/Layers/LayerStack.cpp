#include "alpch.h"
#include "LayerStack.h"

namespace Almond
{
    LayerStack::LayerStack()
    {
    }

    LayerStack::~LayerStack()
    {
    }

    void LayerStack::PushLayer(Layer* layer)
    {
        m_Layers.emplace(m_Layers.begin() + m_LayerInsertIndex, layer);
        m_LayerInsertIndex++;
    }

    void LayerStack::PushOverlay(Layer* overlay)
    {
        m_Layers.emplace_back(overlay);
    }

    void LayerStack::PopLayer(const Layer* layer)
    {
        auto it = std::ranges::find(m_Layers, layer);
        if (it != m_Layers.end())
        {
            m_Layers.erase(it);
            m_LayerInsertIndex--;
        }
    }

    void LayerStack::PopOverlay(const Layer* overlay)
    {
        auto it = std::ranges::find(m_Layers, overlay);
        if (it != m_Layers.end())
            m_Layers.erase(it);
    }
}
