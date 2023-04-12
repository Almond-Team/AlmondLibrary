#pragma once

#include "NodeProcessor.h"
#include "Almond/Core/Identifier.h"

namespace Almond::SoundGraph
{
    class Factory
    {
        Factory() = delete;
        
    public:
        [[nodiscard]] static NodeProcessor* Create(Identifier nodeTypeID, const UUID& nodeID);
        static bool Contains(Identifier nodeTypeID);
    };
}
