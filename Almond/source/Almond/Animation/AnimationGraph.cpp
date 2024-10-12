#include "alpch.h"
#include "AnimationGraph.h"

#include "Almond/Asset/AssetManager.h"
#include "Almond/Debug/Profiler.h"
#include "Almond/Utils/ContainerUtils.h"
#include "Almond/utils/StringUtils.h"

#include <algorithm>

namespace Almond::AnimationGraph
{
    Graph::Graph(std::string_view dbgName, const UUID& id) : NodeProcessor(dbgName, id),
                                                             EndpointOutputStreams(static_cast<NodeProcessor>(*this))
    {
    }


    NodeProcessor* Graph::FindNodeByID(UUID id)
    {
        const auto it = std::ranges::find_if(Nodes, [id](const Scope<NodeProcessor>& nodePtr)
        {
            return nodePtr->ID == id;
        });

        if (it != Nodes.end())
            return it->get();
        return nullptr;
    }


    void Graph::AddNode(Scope<NodeProcessor>&& node)
    {
        AL_CORE_ASSERT(node);
        Nodes.emplace_back(std::move(node));
    }


    void Graph::AddNode(NodeProcessor*&& node)
    {
        AL_CORE_ASSERT(node);
        Nodes.emplace_back(Scope<NodeProcessor>(std::move(node)));
    }


    bool Graph::AddValueConnection(const UUID& sourceNodeID, const Identifier& sourceEndpointID,
                                   const UUID& destinationNodeID,
                                   const Identifier& destinationEndpointID) noexcept
    {
        auto* sourceNode = FindNodeByID(sourceNodeID);
        auto* destinationNode = FindNodeByID(destinationNodeID);

        if (!sourceNode || !destinationNode)
        {
            AL_CORE_ASSERT(false);
            return false;
        }

        AddConnection(sourceNode->OutValue(sourceEndpointID), destinationNode->InValue(destinationEndpointID));
        return true;
    }


    bool Graph::AddEventConnection(const UUID& sourceNodeID, const Identifier& sourceEndpointID,
                                   const UUID& destinationNodeID,
                                   const Identifier& destinationEndpointID) noexcept
    {
        auto* sourceNode = FindNodeByID(sourceNodeID);
        auto* destinationNode = FindNodeByID(destinationNodeID);

        if (!sourceNode || !destinationNode)
        {
            AL_CORE_ASSERT(false);
            return false;
        }

        AddConnection(sourceNode->OutEvent(sourceEndpointID), destinationNode->InEvent(destinationEndpointID));
        return true;
    }


    bool Graph::AddInputValueRoute(Ref<Graph> graph, Identifier graphInputID, const UUID& destinationNodeID,
                                   const Identifier& destinationEndpointID) noexcept
    {
        auto* destinationNode = FindNodeByID(destinationNodeID);
        auto endpoint = std::ranges::find_if(graph->EndpointInputStreams,
                                             [graphInputID](const Scope<StreamWriter>& endpoint)
                                             {
                                                 return endpoint->DestinationID == graphInputID;
                                                 // find EndpointInputStream thats pointing at runtime graphs input value
                                             });

        if (!destinationNode || endpoint == graph->EndpointInputStreams.end())
        {
            AL_CORE_ASSERT(false);
            return false;
        }

        AddConnection((*endpoint)->outV.getViewReference(), destinationNode->InValue(destinationEndpointID));
        return true;
    }

    bool Graph::AddInputValueRouteToGraphOutput(Ref<Graph> graph, Identifier graphInputID,
                                                const Identifier& graphOutValueID) noexcept
    {
        auto endpoint = std::ranges::find_if(graph->EndpointInputStreams,
                                             [graphInputID](const Scope<StreamWriter>& endpoint)
                                             {
                                                 return endpoint->DestinationID == graphInputID;
                                                 // find EndpointInputStream thats pointing at runtime graphs input value
                                             });

        if (endpoint == graph->EndpointInputStreams.end())
        {
            AL_CORE_ASSERT(false);
            return false;
        }

        AddConnection((*endpoint)->outV.getViewReference(), EndpointOutputStreams.InValue(graphOutValueID));

        return true;
    }

    bool Graph::AddInputValueRouteToEvent(Ref<Graph> graph, const Identifier& graphInputID,
                                          const UUID& destinationNodeID,
                                          const Identifier& destinationEndpointID) noexcept
    {
        auto* destinationNode = FindNodeByID(destinationNodeID);

        if (!destinationNode)
        {
            AL_CORE_ASSERT(false);
            return false;
        }

        graph->AddInEvent(graphInputID);
        graph->AddRoute(graph->InEvent(graphInputID), destinationNode->InEvent(destinationEndpointID));
        return true;
    }

    bool Graph::AddToGraphOutputConnection(const UUID& sourceNodeID, const Identifier& sourceEndpointID,
                                           const Identifier& graphOutValueID)
    {
        auto* sourceNode = FindNodeByID(sourceNodeID);

        if (!sourceNode)
        {
            AL_CORE_ASSERT(false);
            return false;
        }

        AddConnection(sourceNode->OutValue(sourceEndpointID), EndpointOutputStreams.InValue(graphOutValueID));
        return true;
    }


    bool Graph::AddToGraphOutEventConnection(const UUID& sourceNodeID, const Identifier& sourceEndpointID,
                                             Ref<Graph> graph,
                                             const Identifier& graphOutEventID, const Identifier& destinationEventID)
    {
        auto* sourceNode = FindNodeByID(sourceNodeID);

        if (!sourceNode)
        {
            AL_CORE_ASSERT(false);
            return false;
        }

        AddRoute(sourceNode->OutEvent(sourceEndpointID), graph->OutEvent(graphOutEventID), destinationEventID);
        return true;
    }


    bool Graph::AddInputValueRouteToGraphOutEventConnection(Ref<Graph> graph, const Identifier& graphInputID,
                                                            const Identifier& graphOutEventID) noexcept
    {
        graph->AddInEvent(graphInputID);
        graph->AddRoute(graph->InEvent(graphInputID), graph->OutEvent(IDs::Event), graphOutEventID);
        return true;
    }


    bool Graph::AddLocalVariableRoute(Identifier graphLocalVariableID, const UUID& destinationNodeID,
                                      const Identifier& destinationEndpointID) noexcept
    {
        auto* destinationNode = FindNodeByID(destinationNodeID);
        auto endpoint = std::ranges::find_if(LocalVariables,
                                             [graphLocalVariableID](const Scope<StreamWriter>& endpoint)
                                             {
                                                 return endpoint->DestinationID == graphLocalVariableID;
                                             });

        if (!destinationNode || endpoint == LocalVariables.end())
        {
            AL_CORE_ASSERT(false);
            return false;
        }

        AddConnection((*endpoint)->outV.getViewReference(), destinationNode->InValue(destinationEndpointID));
        return true;
    }


    bool Graph::AddLocalVariableRouteToGraphOutput(Identifier graphLocalVariableID,
                                                   const Identifier& graphOutValueID) noexcept
    {
        auto endpoint = std::ranges::find_if(LocalVariables,
                                             [graphLocalVariableID](const Scope<StreamWriter>& endpoint)
                                             {
                                                 return endpoint->DestinationID == graphLocalVariableID;
                                             });

        if (endpoint == LocalVariables.end())
        {
            AL_CORE_ASSERT(false);
            return false;
        }

        AddConnection((*endpoint)->outV.getViewReference(), EndpointOutputStreams.InValue(graphOutValueID));
        return true;
    }


    void Graph::Init(const Skeleton* skeleton)
    {
        for (auto& node : Nodes)
            node->Init(skeleton);
    }

    float Graph::Process(float timestep)
    {
        AL_PROFILE_FUNC();
        for (auto& node : Nodes)
            node->Process(timestep);

        return 0.0f;
    }


    void Graph::AddConnection(OutputEvent& source, InputEvent& destination) noexcept
    {
        source.AddDestination(std::make_shared<InputEvent>(destination));
    }


    void Graph::AddConnection(const choc::value::ValueView& source, choc::value::ValueView& destination) noexcept
    {
        destination = source;
    }


    void Graph::AddRoute(InputEvent& source, InputEvent& destination) noexcept
    {
        InputEvent* dest = &destination;
        source.Event = [dest](const Identifier& eventID) { (*dest)(eventID); };
    }


    void Graph::AddRoute(InputEvent& source, OutputEvent& destination, Identifier eventID) noexcept
    {
        OutputEvent* dest = &destination;
        source.Event = [dest](const Identifier& eventID) { (*dest)(eventID); };
    }


    void Graph::AddRoute(OutputEvent& source, OutputEvent& destination, Identifier eventID) noexcept
    {
        OutputEvent* dest = &destination;
        // note: input id is ignored here.  Might want to consider passing it to the output event (?)
        source.AddDestination(std::make_shared<InputEvent>([dest, eventID](Identifier id) { (*dest)(eventID); }));
    }


    AnimationGraph::AnimationGraph(std::string_view dbgName, const UUID& id, const AssetHandle& skeleton) : Graph(
        dbgName, id)
    {
        auto asset = AssetManager::GetAsset<Asset>(skeleton);

        // Note (0x): We store raw skeleton pointer for performance (avoids asset manager lookup and chasing ref counts)
        //            This means we must be careful to re-instantiate the AnimationGraph if anything (such as an asset reload)
        //            happens to the skeleton.
        if (asset && asset->GetAssetType() == AssetType::Skeleton)
        {
            m_Skeleton = &asset.As<SkeletonAsset>()->GetSkeleton();
        }
        if (asset && asset->GetAssetType() == AssetType::MeshSource)
        {
            m_Skeleton = asset.As<MeshSource>()->GetSkeleton();
        }

        out_Event.AddDestination(std::make_shared<InputEvent>([&](const Identifier& eventID)
        {
            OutgoingEvents.push(eventID);
        }));

        AddOutEvent(IDs::Event, out_Event);
        OutgoingEvents.reset(1024);
    }


    AnimationGraph::AnimationGraph(std::string_view dbgName, const UUID& id, const Skeleton* skeleton) :
        Graph(dbgName, id),
        m_Skeleton(skeleton)
    {
    }


    const Skeleton* AnimationGraph::GetSkeleton() const
    {
        return m_Skeleton;
    }


    void AnimationGraph::Init()
    {
        Graph::Init(GetSkeleton());

        auto& outputPose = EndpointOutputStreams.InValue(IDs::Pose);

        // If pose is an int64 then it is not linked to any other nodes in the graph (it would be an array of transforms if that were the case).
        // Initialize pose to be the skeleton rest pose (or leave as identity transforms if there is no skeleton)
        if (outputPose.isInt64())
        {
            if (m_Skeleton)
            {
                outputPose = GetPoseValue(m_Skeleton->GetNumBones());

                Pose* pose = static_cast<Pose*>(outputPose.getRawData());
                auto* poseBoneTransforms = pose->GetBoneTransforms();
                for (size_t i = 0, N = m_Skeleton->GetNumBones(); i < N; ++i)
                {
                    // BoneTransforms[0] is for artificial root bone
                    poseBoneTransforms[i + 1].Translation = m_Skeleton->GetBoneTranslations().at(i);
                    poseBoneTransforms[i + 1].Rotation = m_Skeleton->GetBoneRotations().at(i);
                    poseBoneTransforms[i + 1].Scale = m_Skeleton->GetBoneScales().at(i);
                }
            }
        }

        m_IsInitialized = true;
    }


    float AnimationGraph::GetAnimationDuration() const
    {
        AL_CORE_ASSERT(m_IsInitialized);
        return GetPose()->AnimationDuration;
    }


    float AnimationGraph::GetAnimationTimePos() const
    {
        AL_CORE_ASSERT(m_IsInitialized);
        return GetPose()->AnimationTimePos;
    }


    void AnimationGraph::SetAnimationTimePos(float time)
    {
        for (auto& node : Nodes)
            node->SetAnimationTimePos(time);
    }


    const Pose* AnimationGraph::GetPose() const
    {
        return static_cast<const Pose*>(EndpointOutputStreams.InValue(IDs::Pose).getRawData());
    }


    void AnimationGraph::HandleOutgoingEvents(void* userContext, HandleOutgoingEventFn* handleEvent)
    {
        Identifier eventID;
        while (OutgoingEvents.pop(eventID))
            if (handleEvent)
                handleEvent(userContext, eventID);
    }
} // namespace Almond::AnimationGraph
