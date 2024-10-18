#pragma once

#include "Almond/Asset/Asset.h"

#include "Almond/Animation/AnimationGraph.h"
#include "Almond/Animation/AnimationGraphPrototype.h"

#include "Almond/Editor/NodeGraphEditor/Nodes.h"
#include "Almond/Editor/NodeGraphEditor/PropertySet.h"

namespace Almond
{
    // Wraps AnimationGraph::Prototype as an Asset
    // This asset can be used to create instances of AnimationGraph (from the Prototype)
    //
    // For now this also contains the editor representation of the animation graph.
    // Technically, only the prototype is necessary for the runtime.
    class AnimationGraphAsset : public Asset
    {
    public:
        virtual ~AnimationGraphAsset() override = default;

        static AssetType GetStaticType() { return AssetType::AnimationGraph; }
        virtual AssetType GetAssetType() const override { return GetStaticType(); }

        // Get the skeleton (asset) that this animation graph animates
        AssetHandle GetSkeletonHandle() const;

        // Get the animation assets referenced by this animation graph
        std::vector<AssetHandle> GetAnimationHandles() const;

        Scope<AnimationGraph::Prototype> Prototype;

        Ref<AnimationGraph::AnimationGraph> CreateInstance() const;

        void RegisterDependencies();

        Utils::PropertySet Inputs;
        Utils::PropertySet Outputs;
        Utils::PropertySet LocalVariables;

    private:
        AssetHandle m_SkeletonHandle = 0;
        std::unordered_map<UUID, std::string> m_GraphState = {{0, {}}}; //? Should not have this in Runtime asset
        std::unordered_map<UUID, std::vector<Node*>> m_Nodes = {{0, {}}};
        std::unordered_map<UUID, std::vector<Link>> m_Links = {{0, {}}};

        friend class AnimationGraphNodeEditorModel;
        friend std::string SerializeToYAML(Ref<AnimationGraphAsset>);
        friend bool DeserializeFromYAML(const std::string&, Ref<AnimationGraphAsset>&);
        friend class AnimationGraphAssetSerializer;
    };
} // namespace Almond
