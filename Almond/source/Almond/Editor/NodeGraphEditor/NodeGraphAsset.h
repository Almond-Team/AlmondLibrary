#pragma once

#include "Almond/Asset/Asset.h"

#include "Almond/Editor/NodeGraphEditor/PropertySet.h"
#include "Nodes.h"
#include "Almond/Audio/SoundGraph/SoundGraphPrototype.h"

#include <filesystem>

namespace Almond
{
    // TODO: technically only the Prototype is needed for the runtime from SoundGraphAsset
    class SoundGraphAsset : public Asset
    {
    public:
        std::vector<Node> Nodes;
        std::vector<Link> Links;
        std::string GraphState; //? Should not have this in Runtime asset

        Utils::PropertySet GraphInputs;
        Utils::PropertySet GraphOutputs;

        Ref<SoundGraph::Prototype> Prototype; // TODO: add serialization / caching
        std::filesystem::path CachedPrototype;

        std::vector<UUID> WaveSources;

        SoundGraphAsset() = default;

        static AssetType GetStaticType() { return AssetType::SoundGraphSound; }
        virtual AssetType GetAssetType() const override { return GetStaticType(); }
    };

<<<<<<< HEAD
}
=======
} // namespace Hazel
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

