#pragma once

#include "Animation.h"
#include "NodeProcessor.h"
#include "Skeleton.h"

#include "Almond/Asset/Asset.h"

#include "Almond/Core/Base.h"
#include "Almond/Core/Identifier.h"
#include "Almond/Core/TimeStep.h"

#include <choc/containers/choc_SingleReaderSingleWriterFIFO.h>

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Almond::AnimationGraph
{
    struct IDs
    {
        static constexpr Identifier BlendSpace{"Blend Space"};
        static constexpr Identifier ConditionalBlend{"Conditional Blend"};
        static constexpr Identifier Event{"Event"};
        static constexpr Identifier LerpSecondsPerUnitX{"LerpSecondsPerUnitX"};
        static constexpr Identifier LerpSecondsPerUnitY{"LerpSecondsPerUnitY"};
        static constexpr Identifier OneShot{"One Shot"};
        static constexpr Identifier Pose{"Pose"};
        static constexpr Identifier QuickState{"Quick State"};
        static constexpr Identifier State{"State"};
        static constexpr Identifier StateMachine{"State Machine"};
        static constexpr Identifier Transition{"Transition"};
        static constexpr Identifier X{"X"};
        static constexpr Identifier Y{"Y"};

        IDs() = delete;
    };

    // base "graph" for animations.
    // Used for both AnimationGraph (a graph that produces animation poses)
    // and TranistionGraph (a graph that evaluates whether a transition should occur)
    struct Graph : NodeProcessor, RefCounted
    {
        Graph(std::string_view dbgName, const UUID& id);

        std::vector<Scope<NodeProcessor>> Nodes;
        std::vector<Scope<StreamWriter>> EndpointInputStreams;
        NodeProcessor EndpointOutputStreams;
        std::vector<Scope<StreamWriter>> LocalVariables;

        NodeProcessor* FindNodeByID(UUID id);

        //==============================================================================
        /// Graph Construction Public API

        template <typename T>
        void AddGraphInputStream(Identifier id, T&& externalObjectOrDefaultValue)
        {
            AddInStream(id) = EndpointInputStreams.emplace_back(
                new StreamWriter(std::forward<T>(externalObjectOrDefaultValue), id))->outV;
        }

        template <typename T>
        void AddGraphOutputStream(Identifier id, T& externalObjectOrDefaultValue)
        {
            AddOutStream(id, externalObjectOrDefaultValue);
            EndpointOutputStreams.AddInStream(id);

            AddConnection(Outs.at(id), EndpointOutputStreams.Ins.at(id));
        }

        template <typename T>
        void AddLocalVariableStream(Identifier id, T&& externalObjectOrDefaultValue)
        {
            LocalVariables.emplace_back(new StreamWriter(std::forward<T>(externalObjectOrDefaultValue), id));
        }

        void AddNode(Scope<NodeProcessor>&& node);
        void AddNode(NodeProcessor*&& node);

        //==============================================================================
        /// Graph Connections Public API

        // Node Output Value -> Node Input Value
        bool AddValueConnection(const UUID& sourceNodeID, const Identifier& sourceEndpointID,
                                const UUID& destinationNodeID,
                                const Identifier& destinationEndpointID) noexcept;

        // Node Output Event -> Node Input Event
        bool AddEventConnection(const UUID& sourceNodeID, const Identifier& sourceEndpointID,
                                const UUID& destinationNodeID,
                                const Identifier& destinationEndpointID) noexcept;

        // Graph Input Value -> Node Input Value
        bool AddInputValueRoute(Ref<Graph> graph, Identifier graphInputID, const UUID& destinationNodeID,
                                const Identifier& destinationEndpointID) noexcept;

        // Graph Input Value -> Graph Output Value
        bool AddInputValueRouteToGraphOutput(Ref<Graph> graph, Identifier graphInputID,
                                             const Identifier& graphOutValueID) noexcept;

        // Graph Input Value (trigger) -> Node Input Event
        bool AddInputValueRouteToEvent(Ref<Graph> graph, const Identifier& graphInputID, const UUID& destinationNodeID,
                                       const Identifier& destinationEndpointID) noexcept;

        // Node Output Value -> Graph Output Value
        bool AddToGraphOutputConnection(const UUID& sourceNodeID, const Identifier& sourceEndpointID,
                                        const Identifier& graphOutValueID);

        /** Node Output Event -> Graph Output Event */
        bool AddToGraphOutEventConnection(const UUID& sourceNodeID, const Identifier& sourceEndpointID,
                                          Ref<Graph> graph,
                                          const Identifier& graphOutEventID, const Identifier& destinationEventID);

        // Graph Input Value (trigger) -> Graph Output Event
        bool AddInputValueRouteToGraphOutEventConnection(Ref<Graph> graph, const Identifier& graphInputID,
                                                         const Identifier& graphOutEventID) noexcept;

        /** Graph Local Variable (StreamWriter) -> Node Input Value. Local Variable must not be of function type! */
        bool AddLocalVariableRoute(Identifier graphLocalVariableID, const UUID& destinationNodeID,
                                   const Identifier& destinationEndpointID) noexcept;

        /** Graph Local Variable (StreamWriter) -> Graph Output Value. Local Variable must not be of function type! */
        bool AddLocalVariableRouteToGraphOutput(Identifier graphLocalVariableID,
                                                const Identifier& destinationEndpointID) noexcept;

        //==============================================================================
        /// (Animation)NodeProcessor Public API
        void Init(const Skeleton*) override;
        float Process(float timestep) override;

    private:
        //==============================================================================
        /// Graph Connections Internal Methods

        void AddConnection(OutputEvent& source, InputEvent& destination) noexcept;
        void AddConnection(const choc::value::ValueView& source, choc::value::ValueView& destination) noexcept;

        void AddRoute(InputEvent& source, InputEvent& destination) noexcept;
        void AddRoute(InputEvent& source, OutputEvent& destination, Identifier eventID) noexcept;
        void AddRoute(OutputEvent& source, OutputEvent& destination, Identifier eventID) noexcept;
    };


    // AnimationGraph is responsible for updating a character's AnimationData each frame
    // It is a directed graph of nodes that defines the "logic" for how to evaluate the pose
    // that a rigged mesh should be placed into each frame
    struct AnimationGraph : Graph
    {
        AnimationGraph(std::string_view dbgName, const UUID& id, const AssetHandle& skeleton);
        AnimationGraph(std::string_view dbgName, const UUID& id, const Skeleton* skeleton);

        void Init();
        const Skeleton* GetSkeleton() const;

        float GetAnimationDuration() const override;
        float GetAnimationTimePos() const override;
        void SetAnimationTimePos(float timePos) override;

        const Pose* GetPose() const;

        using HandleOutgoingEventFn = void(void* userContext, Identifier eventID);

        //Flushes any outgoing events that are currently queued.
        // This must be called periodically if the graph is generating events, otherwise
        // the FIFO will overflow.
        void HandleOutgoingEvents(void* userContext, HandleOutgoingEventFn* handleEvent);

    private:
        const Skeleton* m_Skeleton = nullptr;
        bool m_IsInitialized = false;

        OutputEvent out_Event;
        choc::fifo::SingleReaderSingleWriterFIFO<Identifier> OutgoingEvents;
    };
} // namespace Almond::AnimationGraph
