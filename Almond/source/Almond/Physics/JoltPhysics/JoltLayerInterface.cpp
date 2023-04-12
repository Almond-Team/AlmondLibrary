#include "alpch.h"
#include "JoltLayerInterface.h"

namespace Almond
{
    JoltLayerInterface::JoltLayerInterface()
    {
        const uint32_t layerCount = PhysicsLayerManager::GetLayerCount();
        m_BroadPhaseLayers.resize(layerCount);

        for (const auto& layer : PhysicsLayerManager::GetLayers())
        {
            m_BroadPhaseLayers[layer.LayerID] = JPH::BroadPhaseLayer(layer.LayerID);
        }
    }

    JPH::BroadPhaseLayer JoltLayerInterface::GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const
    {
        AL_CORE_VERIFY(inLayer < m_BroadPhaseLayers.size());
        return m_BroadPhaseLayers[inLayer];
    }

}
