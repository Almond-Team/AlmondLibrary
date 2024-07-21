#pragma once

#include "Almond/Asset/Asset.h"

#include "Almond/Audio/SoundGraph/SoundGraphPrototype.h"

#include "Almond/Editor/NodeGraphEditor/Nodes.h"
#include "Almond/Editor/NodeGraphEditor/PropertySet.h"

#include <filesystem>

namespace Almond
{
    // TODO: technically only the Prototype is needed for the runtime from SoundGraphAsset
    class SoundGraphAsset : public Asset
    {
    public:
        std::vector<Node*> Nodes;
        std::vector<Link> Links;
        std::string GraphState; //? Should not have this in Runtime asset

        Utils::PropertySet GraphInputs;
        Utils::PropertySet GraphOutputs;
        Utils::PropertySet LocalVariables;

        Ref<SoundGraph::Prototype> Prototype; // TODO: add serialization / caching
        std::filesystem::path CachedPrototype;

        std::vector<UUID> WaveSources;

        SoundGraphAsset() = default;

        ~SoundGraphAsset() override
        {
            for (auto* node : Nodes)
                delete node;
        }

        static AssetType GetStaticType() { return AssetType::SoundGraphSound; }
        AssetType GetAssetType() const override { return GetStaticType(); }
    };
} // namespace Almond
