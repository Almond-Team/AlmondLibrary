#pragma once

#include "NodeProcessor.h"

#include "Almond/Core/Base.h"
#include "Almond/Core/Identifier.h"
#include "Almond/Core/Ref.h"
#include "Almond/Core/UUID.h"

namespace Almond::AnimationGraph
{
    struct AnimationGraph;
    struct Prototype;

    class Factory
    {
        Factory() = delete;

    public:
        [[nodiscard]] static NodeProcessor* Create(const Identifier& nodeTypeID, const UUID& nodeID, uint32_t poseSize);
        static bool Contains(const Identifier& nodeTypeID);
    };

    Ref<AnimationGraph> CreateInstance(const Prototype& prototype);
}
