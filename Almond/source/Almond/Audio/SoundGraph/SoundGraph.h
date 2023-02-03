#pragma once

#include "NodeProcessor.h"
#include "WaveSource.h"
#include "Nodes/WavePlayer.h"

#include "containers/choc_SingleReaderSingleWriterFIFO.h"

#include <ranges>

#define LOG_DBG_MESSAGES 0

#if LOG_DBG_MESSAGES
#define DBG(...) AL_CORE_WARN(__VA_ARGS__)
#else
#define DBG(...)
#endif

#define DECLARE_ID(name) static constexpr Identifier name{ #name }

namespace Almond::SoundGraph
{
	//==============================================================================
	/// Raw Sound Graph containing Inputs, Outputs and Nodes
	struct SoundGraph final : NodeProcessor, RefCounted
	{
		struct IDs
		{
			DECLARE_ID(InLeft);
			DECLARE_ID(InRight);
			DECLARE_ID(OutLeft);
			DECLARE_ID(OutRight);

			DECLARE_ID(Play);
			DECLARE_ID(Stop);


			DECLARE_ID(OnFinished);
		private:
			IDs() = delete;
		};

		explicit SoundGraph(std::string_view dbgName, UUID id)
			: NodeProcessor(dbgName.data(), id), EndpointOutputStreams(*this)
		{
			AddInEvent(IDs::Play);
			AddInEvent(IDs::Stop);

			
			AddOutEvent(IDs::OnFinished).Destination = std::make_shared<InputEvent>(*this,
				[&](float v)
				{
					static constexpr float dummyValue = 1.0f;
					const choc::value::ValueView value(choc::value::Type::createFloat32(), (void*)&dummyValue, nullptr);
					OutgoingEvents.push({ CurrentFrame, IDs::OnFinished, value });
				});

			OutgoingEvents.reset(1024);
			OutgoingMessages.reset(1024);
		}

		std::vector<std::unique_ptr<NodeProcessor>> Nodes;
		std::vector<WavePlayer*> WavePlayers;
		std::vector<std::unique_ptr<StreamWriter>> EndpointInputStreams;
		NodeProcessor EndpointOutputStreams; // TODO: outputs might get invalidated if the graph is ever relocated

		std::vector<Identifier> OutputChannelIDs;

		/** Reset Graph to its initial state. */
		// TODO: create new clone from the Prototype, or somehow reset graph to its initial snapshot state?
		void Reset()
		{
			OutgoingEvents.reset(1024);
			OutgoingMessages.reset(1024);
		}
		
		//==============================================================================
		NodeProcessor* FindNodeByID(UUID id)
		{
			const auto it = std::ranges::find_if(Nodes,
			                                     [id](const std::unique_ptr<NodeProcessor>& nodePtr)
			                                     {
				                                     return nodePtr->ID == id;
			                                     });

			if (it != Nodes.end()) return it->get();
			return nullptr;
		}

		//==============================================================================
		/// Graph Construction Public API
		
		template<typename T>
		void AddGraphInputStream(Identifier id, T&& externalObjectOrDefaultValue)
		{
			// TODO: concider replacing this vector with NodeProcessor with dynamic topology?
			EndpointInputStreams.emplace_back(new StreamWriter(AddInStream(id), std::forward<T>(externalObjectOrDefaultValue), id));
		}

		std::vector<float> out_Channels;
		void AddGraphOutputStream(Identifier id)
		{
			AddOutStream<float>(id, out_Channels.emplace_back(0.0f));
			EndpointOutputStreams.AddInStream(id);

			for (uint32_t ch = 0; ch < Outs.size(); ++ch)
			{
				AddConnection(Outs.at(id), EndpointOutputStreams.Ins.at(id));
			}
		}

		void AddNode(std::unique_ptr<NodeProcessor>&& node)
		{
			AL_CORE_ASSERT(node);
			Nodes.emplace_back(std::move(node));
		}

		void AddNode(NodeProcessor*&& node)
		{
			Nodes.emplace_back(std::unique_ptr<NodeProcessor>(node));
		}

	private:
		//==============================================================================
		/// Graph Connections Internal Methods

		void AddConnection(OutputEvent& source, InputEvent& destination) noexcept
		{
			source.Destination = std::make_shared<InputEvent>(destination);
		}

		void AddConnection(const choc::value::ValueView& source, choc::value::ValueView& destination) noexcept
		{
			destination = source;
		}

		/** Connect Input Event to Input Event */
		void AddRoute(InputEvent& source, InputEvent& destination) noexcept
		{
			InputEvent* dest = &destination;
			source.Event = [dest](float v) { *dest << (v); };
		}

		/** Connect Output Event to Output Event */
		void AddRoute(OutputEvent& source, OutputEvent& destination) noexcept
		{
			OutputEvent* dest = &destination;
			source.Destination = std::make_shared<InputEvent>(*this, [dest](float v) { *dest << (v); });
		}

	public:
		//==============================================================================
		/// Graph Connections Public API

		/** Node Output Value -> Node Input Value */
		void AddValueConnection(UUID sourceNodeID, Identifier sourceNodeEndpointID, UUID destinationNodeID, Identifier destinationNodeEndpointID) noexcept
		{
			auto* sourceNode = FindNodeByID(sourceNodeID);
			auto* destinationNode = FindNodeByID(destinationNodeID);

			AL_CORE_ASSERT(sourceNode);
			AL_CORE_ASSERT(destinationNode);

			AddConnection(sourceNode->OutValue(sourceNodeEndpointID), destinationNode->InValue(destinationNodeEndpointID));
		}

		/** Node Output Event -> Node Input Event */
		void AddEventConnection(UUID sourceNodeID, Identifier sourceNodeEndpointID, UUID destinationNodeID, Identifier destinationNodeEndpointID) noexcept
		{
			auto* sourceNode = FindNodeByID(sourceNodeID);
			auto* destinationNode = FindNodeByID(destinationNodeID);

			AL_CORE_ASSERT(sourceNode);
			AL_CORE_ASSERT(destinationNode);

			AddConnection(sourceNode->OutEvent(sourceNodeEndpointID), destinationNode->InEvent(destinationNodeEndpointID));
		}

		/** Graph Input Value -> Node Input Value */
		void AddInputValueRoute(Identifier graphInputEventID, UUID destinationNodeID, Identifier destinationNodeEndpointID) noexcept
		{
			auto* destinationNode = FindNodeByID(destinationNodeID);

			AL_CORE_ASSERT(destinationNode);

			const auto endpoint = std::ranges::find_if(EndpointInputStreams,
			                                           [graphInputEventID](const std::unique_ptr<StreamWriter>& endpoint) { return endpoint->DestinationID == graphInputEventID; });
			
			AL_CORE_ASSERT(endpoint != EndpointInputStreams.end());


			AddConnection(/*InValue(graphInputEventID)*/ (*endpoint)->outV.getViewReference(), destinationNode->InValue(destinationNodeEndpointID));
		}

		/** Graph Input Event -> Node Input Event */
		void AddInputEventsRoute(Identifier graphInputEventID, UUID destinationNodeID, Identifier destinationNodeEndpointID) noexcept
		{
			auto* destinationNode = FindNodeByID(destinationNodeID);

			AL_CORE_ASSERT(destinationNode);

			AddRoute(InEvent(graphInputEventID), destinationNode->InEvent(destinationNodeEndpointID));
		}

		/** Node Output Value -> Graph Output Value */
		void AddToGraphOutputConnection(UUID sourceNodeID, Identifier sourceNodeEndpointID, Identifier graphOutValueID)
		{
			auto* sourceNode = FindNodeByID(sourceNodeID);

			AL_CORE_ASSERT(sourceNode);

			AddConnection(sourceNode->OutValue(sourceNodeEndpointID), EndpointOutputStreams.InValue(graphOutValueID));
		}

		/** Node Output Event -> Graph Output Event */
		void AddToGraphOutEventConnection(UUID sourceNodeID, Identifier sourceNodeEndpointID, Identifier graphOutEventID)
		{
			auto* sourceNode = FindNodeByID(sourceNodeID);
			AL_CORE_ASSERT(sourceNode);

			AddRoute(sourceNode->OutEvent(sourceNodeEndpointID), OutEvent(graphOutEventID));
		}

		//==============================================================================
		void Init() final
		{
			for (auto& node : Nodes)
			{
				if (auto* wavePlayer = dynamic_cast<WavePlayer*>(node.get()))
				{
					WavePlayers.push_back(wavePlayer);
				}
			}

			// Initialization order implied by the order of adding nodes to the graph
			for (const auto& node : Nodes)
			{
				node->Init();
			}

			bIsInitialized = true;
		}

		void BeginProcessBlock()
		{
			for (const auto& wavePlayer : WavePlayers)
			{
				wavePlayer->buffer.Refill();
			}
		}

		void Process() final
		{
			for (const auto& node : Nodes)
			{
				node->Process(); //? This unique_ptr-> access is very heavy to do every frame
			}

			++CurrentFrame;
		}

		//==============================================================================
		/// Graph Render Public API

		bool IsPlayable() const { return bIsInitialized; }

		/** Used in handleOutgoingEvents. */
		using HandleOutgoingEventFn = void(void* userContext, uint64_t frameIndex, Identifier endpointName, const choc::value::ValueView&);
		/** Used in handleOutgoingEvents. */
		using HandleConsoleMessageFn = void(void* userContext, uint64_t frameIndex, const char* message);

		/**
			Flushes any outgoing event and console messages that are currently queued.
			This must be called periodically if the graph is generating events, otherwise
			the FIFO will overflow.
		*/
		void HandleOutgoingEvents(void* userContext, HandleOutgoingEventFn* handleEvent, HandleConsoleMessageFn* handleConsoleMessage)
		{
			OutgoingEvent outEvent;
			while (OutgoingEvents.pop(outEvent))
			{
				handleEvent(userContext, outEvent.FrameIndex, outEvent.EndpointID, outEvent.value);
			}

			OutgoingMessage outMessage;
			while (OutgoingMessages.pop(outMessage))
			{
				handleConsoleMessage(userContext, outMessage.FrameIndex, outMessage.Message);
			}
		}

		// TODO: should this be queued and processed at the beginning of the next callback?
		bool SendInputValue(uint32_t endpointID, choc::value::ValueView value)
		{
			const auto endpoint = std::ranges::find_if(EndpointInputStreams,
			                                           [endpointID](const std::unique_ptr<StreamWriter>& endpoint)
			                                           {
				                                           return static_cast<uint32_t>(endpoint->DestinationID) == endpointID;
			                                           });
			if (endpoint == EndpointInputStreams.end()) return false;

			*(*endpoint) << value;
			
			return true;
		}

		// TODO: should this be queued and processed at the beginning of the next callback?
		bool SendInputEvent(Identifier endpointID, const choc::value::ValueView& value)
		{
			const auto endpoint = InEvs.find(endpointID);

			if (endpoint == InEvs.end()) return false;

			// TODO: for now only handling floats, might remove function argument in the future
			endpoint->second << static_cast<float>(value);
		}

		std::vector<Identifier> GetInputEventEndpoints() const
		{
			std::vector<Identifier> handles;
			handles.reserve(InEvs.size());

			for (const auto& handle : InEvs | std::views::keys)
			{
				handles.push_back(handle);
			}

			return handles;
		}

		std::vector<Identifier> GetParameters() const
		{
			std::vector<Identifier> handles;
			handles.reserve(EndpointInputStreams.size());

			for (const auto& endpoint : EndpointInputStreams)
			{
				handles.push_back(endpoint->DestinationID);
			}

			return handles;
		}

		using RefillCallback = bool(*)(Audio::WaveSource&, void* userData, uint32_t numFrames);
		void SetRefillWavePlayerBufferCallback(RefillCallback callback, void* userData, uint32_t numFrames)
		{
			for (auto& node : Nodes)
			{
				if (auto* wavePlayer = dynamic_cast<WavePlayer*>(node.get()))
				{
					wavePlayer->buffer.onRefill = [callback, userData, numFrames](Audio::WaveSource& source) { return callback(source, userData, numFrames); };
				}
			}
		}

	private:
		bool bIsInitialized = false;
		uint64_t CurrentFrame = 0;

		// TODO: provide access to outgoing messages and events queues thoughout the graph
		struct OutgoingEvent
		{
			uint64_t FrameIndex;
			Identifier EndpointID;
			choc::value::ValueView value;
		};
		struct OutgoingMessage
		{
			uint64_t FrameIndex;
			const char* Message;
		};
		choc::fifo::SingleReaderSingleWriterFIFO<OutgoingEvent> OutgoingEvents;
		choc::fifo::SingleReaderSingleWriterFIFO<OutgoingMessage> OutgoingMessages;

	};

<<<<<<< HEAD
}
=======
} // namespace Hazel::SoundGraph
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

#undef DECLARE_ID
#undef LOG_DBG_MESSAGES
#undef DBG

