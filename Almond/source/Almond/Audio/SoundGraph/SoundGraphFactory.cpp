#include "alpch.h"
#include "SoundGraphFactory.h"

#include "Nodes/NodeTypes.h"

#define NODE(name) { Identifier(#name), [](UUID nodeID) { return new name(#name, nodeID); } }
#define NODE_T(name, className) { Identifier(name), [](UUID nodeID) { return new className(name, nodeID); } }

namespace Almond::SoundGraph
{
    //==============================================================================
    using Registry = std::unordered_map<Identifier, std::function<NodeProcessor*(UUID nodeID)>>;

    static const Registry NodeProcessors
    {
        NODE(WavePlayer),
        // Math nodes
        NODE(AddFloats),
        NODE_T("MultiplyAudioFloat",	MultFloats),
        NODE_T("MultiplyFloatFloat",	MultFloats),
        // Array nodes
        NODE_T("GetFloat",			Get<float>),
        NODE_T("GetInt",				Get<int>),
        NODE_T("GetWave",				Get<int64_t>),
        NODE_T("GetRandomFloat",		RandomGet<float>),
        NODE_T("GetRandomInt",		RandomGet<int>),
        NODE_T("GetRandomWave",		RandomGet<int64_t>),
        // Generator nodes
        NODE(Noise),
        NODE_T("RandomFloat",			Random<float>),
        NODE_T("RandomInt",			Random<int>),
    };

    //==============================================================================
    NodeProcessor* Factory::Create(Identifier nodeTypeID, const UUID nodeID)
    {
        if (!NodeProcessors.contains(nodeTypeID))
        {
            // TODO: other node types
            if (nodeTypeID.GetDBGName())
            {
                AL_CORE_ERROR("SoundGraph::Factory::Create - Node with type ID {} is not in the registry", nodeTypeID.GetDBGName());
            }
            else
            {
                AL_CORE_ERROR("SoundGraph::Factory::Create - Node with type ID {} is not in the registry", static_cast<uint32_t>(nodeTypeID));
            }

            return nullptr;
        }

        return NodeProcessors.at(nodeTypeID)(nodeID);
    }

}

