#include "alpch.h"
#include "GraphGeneration.h"

#include "Almond/Audio/SoundGraph/Nodes/NodeTypes.h"
#include "Almond/Audio/SoundGraph/NodeProcessor.h"
#include "Almond/Audio/SoundGraph/SoundGraphFactory.h"
#include "Almond/Audio/SoundGraph/SoundGraphPrototype.h"

#include "Almond/Serialization/MemoryStream.h"

#include "text/choc_StringUtilities.h"

namespace Almond::SoundGraph
{
	namespace Utils
	{
		bool isDigit(char c) { return c >= '0' && c <= '9'; };
		bool isSafeIdentifierChar(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || isDigit(c); };
		bool containsChar(const std::string& s, char c) noexcept
		{
			return s.find(c) != std::string::npos;
		};
		auto containsChar(const char* s, char c) noexcept
		{
			if (s == nullptr) return false;

			for (; *s != 0; ++s)
			{
				if (*s == c) return true;
			}

			return false;
		};

		static std::string MakeSafeIdentifier(std::string name)
		{
			// TODO: this is taken straight from soul stuff, move this to some sort of utility header
			auto makeSafeIdentifierName = [](std::string s) -> std::string
			{
				for (auto& c : s)
				{
					if (containsChar(" ,./;", c))
					{
						c = '_';
					}
				}

				std::erase_if(s, [&](char c) { return !isSafeIdentifierChar(c); });

				// Identifiers can't start with a digit
				if (isDigit(s[0]))
				{
					s = "_" + s;
				}

				return s;
			};
			name = makeSafeIdentifierName(name);

			constexpr const char* reservedWords[] =
			{
				"alignas", "alignof", "and", "and_eq", "asm", "atomic_cancel", "atomic_commit", "atomic_noexcept", "auto",
				"bitand", "bitor", "bool", "break", "case", "catch", "char", "char8_t", "char16_t", "char32_t", "class",
				"compl", "concept", "const", "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await",
				"co_return", "co_yield", "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum",
				"explicit", "export", "extern", "false", "float", "for", "friend", "goto", "if", "inline", "int", "long",
				"mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq", "private",
				"protected", "public", "reflexpr", "register", "reinterpret_cast", "requires", "return", "short", "signed",
				"sizeof", "static", "static_assert", "static_cast", "struct", "switch", "synchronized", "template", "this",
				"thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned", "using",
				"virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq"
			};

			for (auto r : reservedWords)
			{
				if (name == r) return name + "_";
			}

			return name;
		}
		static std::string MangleStructOrFunctionName(const std::string& namespacedName)
		{
			return MakeSafeIdentifier(choc::text::replace(namespacedName, ":", "_"));
		}

		template <typename Vector, typename Type>
		bool Contains(const Vector& v, Type&& i)
		{
			return std::find(std::begin(v), std::end(v), i) != v.end();
		}

		template<typename Vector, typename Type>
		bool AppendIfNotPresent(Vector& v, Type&& i)
		{
			if (Contains(v, i)) return false;

			v.push_back(i);
			return true;
		}
	}

	//==============================================================================
	struct Parser
	{
		Parser(GraphGeneratorOptions& options, const Ref<Prototype>& outSoundGraph)
			: Options(options), Graph(options.Graph), OutSoundGraph(outSoundGraph)
		{
			AL_CORE_ASSERT(Options.Model);
			AL_CORE_ASSERT(Options.Graph);
			AL_CORE_ASSERT(OutSoundGraph);
		}

		//==============================================================================
		GraphGeneratorOptions& Options;
		Ref<SoundGraphAsset> Graph;
        Ref<Prototype> OutSoundGraph;
		std::vector<UUID> OutWaveAssets;

		std::unordered_map<std::string, uint32_t> NodeIDMap;

		//==============================================================================
		bool IsWaveAsset(choc::value::ValueView value) { return value.isInt64() && !value.isInt32(); }
        bool IsWaveAsset(const choc::value::Type& type) { return type.isInt64() && !type.isInt32(); }

		//==============================================================================
		bool Run()
		{
			// TODO: validate all nodes, if a node has no connections, don't parse it

			ConstructIO();

			ParseInputParameters();
			
			// TODO: Output parameters

			ParseNodes();

			ParseConnections();

			// Collect all of the wave assets used by this patch for streaming
			ParseWaveReferences();

			// TODO: collect all the errors, potentially stop parsing at the first error encountered
			return true;
		}

		//==============================================================================
		void ConstructIO()
		{
			OutSoundGraph->Inputs.reserve(Options.NumInChannels);
			for (int i = 0; i < Options.NumInChannels; ++i)
			{
				const std::string idStr = std::string("In_") + std::to_string(i);
				const Identifier id(idStr.c_str());
				OutSoundGraph->Inputs.emplace_back(id, choc::value::Value(0.0f));
			}

			OutSoundGraph->Outputs.reserve(Options.NumOutChannels);
			for (int i = 0; i < Options.NumOutChannels; ++i)
			{
				const std::string idStr = std::string("Out_") + std::to_string(i);
				const Identifier id(idStr.c_str());
				OutSoundGraph->Outputs.emplace_back(id, choc::value::Value(0.0f));

				// TODO: make them reference raw member variables
				OutSoundGraph->OutputChannelIDs.push_back(id); // Store channel IDs to access in the audio callback
			}
		}

		//==============================================================================
        void ParseInputParameters()
        {
            // TODO:    parse initial values into some sort of 'Init' struct,
            //          or just use the PropertySet directly to set values after the patch has been compiled

            const Almond::Utils::PropertySet& inputs = Graph->GraphInputs;

            for (const auto& inputName : inputs.GetNames())
            {
                choc::value::Value value = inputs.GetValue(inputName);

                const bool isArray = value.isArray();
                const choc::value::Type& type = isArray ? value.getType().getElementType() : value.getType();

				AL_CORE_ASSERT(!type.isObject());

                OutSoundGraph->Inputs.emplace_back(Identifier(inputName), value);
            }
        }

		//==============================================================================
		void ParseNodes()
		{
			const std::vector<Node>& nodes = Graph->Nodes;
			const Almond::Utils::PropertySet& graphInputs = Graph->GraphInputs;

			// TODO: the order matters, as it determintes initialization order

			for (const auto& node : nodes)
			{
				const std::string nodeName = node.Name;
				std::string safeName = Utils::MakeSafeIdentifier(nodeName);

				// TODO: these names might have changed
				if (safeName == "Input_Action" || safeName == "Output_Audio" || safeName == "Input" || safeName == "Output" || safeName == "On_Finished") continue;

				OutSoundGraph->Nodes.emplace_back(Identifier(choc::text::replace(safeName, "_", "")), node.ID);
				
				Prototype::Node& graphNode = OutSoundGraph->Nodes.back();

				const uint32_t defaultPlugsToAdd = static_cast<uint32_t>(std::ranges::count_if(node.Inputs, [](const Pin& in) { return !in.Value.isVoid(); }));
				graphNode.DefaultValuePlugs.reserve(defaultPlugsToAdd);

				// Default input values
				for (const auto& input : node.Inputs)
				{
					choc::value::ValueView value = input.Value;

					// connected pins are not Void
					if (value.isVoid()) continue;

					const std::string inputValueName = choc::text::replace(Utils::MakeSafeIdentifier(input.Name), "_", "");
					const Identifier destinationID(inputValueName);
					graphNode.DefaultValuePlugs.emplace_back(destinationID, choc::value::Value(input.Value));
				}
			}
		}

		NodeProcessor* CreateNode(std::string_view nodeName, const UUID nodeID)
		{
			NodeProcessor* node = Factory::Create(Identifier(nodeName), nodeID);

			if (!node)
			{
				AL_CORE_ERROR("[SoundGraph] Parser. Node type '{}' is not implemented!", nodeName);
				AL_CORE_ASSERT(false);
			}

			return node;
		}

		//==============================================================================
		void ParseConnections()
		{
			const std::vector<Link>& links = Graph->Links;

			// TODO: connection order matters, need to start from the graph Inputs

			for (const auto& link : links)
			{
				const Pin* sourcePin = Options.Model->FindPin(link.StartPinID);
				const Pin* destPin = Options.Model->FindPin(link.EndPinID);

				if (!sourcePin || !destPin) continue;

				const Node* sourceNode = Options.Model->FindNode(sourcePin->NodeID);
				const Node* destNode = Options.Model->FindNode(destPin->NodeID);

				if (!sourceNode || !destNode) continue;

				std::string sourceNodeName = Utils::MakeSafeIdentifier(sourceNode->Name);
				std::string destNodeName = Utils::MakeSafeIdentifier(destNode->Name);
				std::string sourcePinName = Utils::MakeSafeIdentifier(sourcePin->Name);
				std::string destPinName = Utils::MakeSafeIdentifier(destPin->Name);

				sourcePinName = choc::text::replace(sourcePinName, "_", "");
				destPinName = choc::text::replace(destPinName, "_", "");

				// TODO: handle default "value plugs"

				// First handle special cases of graph inputs
				// then other node connections
				if (sourceNodeName == "Input_Action")
				{
					const Prototype::Node* destination = FindNodeByID(destNode->ID);
					AL_CORE_ASSERT(destination);

					const Identifier inputActionID = sourcePinName == "Play"	? SoundGraph::IDs::Play
																				: sourcePinName == "Stop"	? SoundGraph::IDs::Stop
																											: Identifier();
					// Invalid Input Action ID
					{
						AL_CORE_ASSERT(inputActionID != Identifier());
						// TODO: collect error and terminate compilation
					}

					// In Event -> In Event
					OutSoundGraph->Connections.emplace_back(Prototype::Connection::Endpoint{ OutSoundGraph->ID, inputActionID },
															Prototype::Connection::Endpoint{ destNode->ID, Identifier(destPinName) },
															Prototype::Connection::GraphEvent_NodeEvent);
				}
				else if (destNodeName == "Output_Audio")
				{
					//? For now only supporting Stereo channel layout

					const Prototype::Node* source = FindNodeByID(sourceNode->ID); //? don't think this is needed anymore, should validate nodes before this point
					AL_CORE_ASSERT(source);

					// TODO: ensure we can only connect one NodeProcessor to Output Audio, or implement some sort of automatic stream mixing plug

					const std::string outChannel = choc::text::replace(sourcePinName, "_", "");
					const std::string inChannel = destPinName == "Left" ? "audioOut_0" : "audioOut_1";

					const uint32_t channelIndex = destPinName == "Left" ? 0 : 1;

					OutSoundGraph->Connections.emplace_back(Prototype::Connection::Endpoint{ sourceNode->ID, Identifier(outChannel) },
															Prototype::Connection::Endpoint{ 0 /*EndpointOutputStreams.ID*/, OutSoundGraph->OutputChannelIDs[channelIndex] },
															Prototype::Connection::NodeValue_GraphValue);
				}
				else if (destNodeName == "On_Finished")
				{
					OutSoundGraph->Connections.emplace_back(Prototype::Connection::Endpoint{ sourceNode->ID, Identifier(sourcePinName) },
															Prototype::Connection::Endpoint{ OutSoundGraph->ID, Identifier(destPinName) },
															Prototype::Connection::NodeEvent_GraphEvent);
				}
				else if (sourceNodeName == "Input")
				{
					const Prototype::Node* destination = FindNodeByID(destNode->ID);
					AL_CORE_ASSERT(destination);

					// Route Graph Inputs to events of node processors
					// Differentiate between Events and Values
					
					if (sourcePin->Type == PinType::Function || sourcePin->Type == PinType::Flow)
					{
						OutSoundGraph->Connections.emplace_back(Prototype::Connection::Endpoint{ OutSoundGraph->ID, Identifier(sourcePinName) },
																Prototype::Connection::Endpoint{ destNode->ID, Identifier(destPinName) },
																Prototype::Connection::GraphEvent_NodeEvent);
					}
					else
					{
						OutSoundGraph->Connections.emplace_back(Prototype::Connection::Endpoint{ OutSoundGraph->ID, Identifier(sourcePinName) },
																Prototype::Connection::Endpoint{ destNode->ID, Identifier(destPinName) },
																Prototype::Connection::GraphValue_NodeValue);
					}
				}
				else
				{
					// Inner routing between Nodes

					const Prototype::Node* source = FindNodeByID(sourceNode->ID);
					const Prototype::Node* destination = FindNodeByID(destNode->ID);
					
					AL_CORE_ASSERT(source);
					AL_CORE_ASSERT(destination);

					if (sourcePin->Type == PinType::Function || sourcePin->Type == PinType::Flow)
					{
						OutSoundGraph->Connections.emplace_back(Prototype::Connection::Endpoint{ sourceNode->ID, Identifier(sourcePinName) },
																Prototype::Connection::Endpoint{ destNode->ID, Identifier(destPinName) },
																Prototype::Connection::NodeEvent_NodeEvent);
					}
					else
					{
						OutSoundGraph->Connections.emplace_back(Prototype::Connection::Endpoint{ sourceNode->ID, Identifier(sourcePinName) },
																Prototype::Connection::Endpoint{ destNode->ID, Identifier(destPinName) },
																Prototype::Connection::NodeValue_NodeValue);
					}
				}
			}
		}

		Prototype::Node* FindNodeByID(const UUID& id)
		{
			const auto it = std::ranges::find_if(OutSoundGraph->Nodes, [id](const Prototype::Node& nodePtr)
	         {
	             return nodePtr.ID == id;
	         });

			if (it != OutSoundGraph->Nodes.end())  return &(*it);

			return nullptr;
		}

		//==============================================================================
		void ParseWaveReferences()
		{
			// Find wave asset handles directly assigned to node input pins
			for (const auto& node : Graph->Nodes)
			{
				for (const auto& input : node.Inputs)
				{
					choc::value::ValueView value = input.Value;

					if (value.isVoid()) continue;

					if (IsWaveAsset(value))
					{
						AL_CORE_WARN("ParseWaveReferences() - Found Wave Asset reference pin!");

						// TODO: gather all used wave refs somewhere else, perhaps directly by parsing WavePlayer nodes and GraphInputs
						Utils::AppendIfNotPresent(OutWaveAssets, static_cast<uint64_t>(value.get<int64_t>()));
					}
				}
			}

			// Find wave asset handles in Graph Inputs
			for (const auto& graphInputName : Graph->GraphInputs.GetNames())
			{
				choc::value::Value value = Graph->GraphInputs.GetValue(graphInputName);
				const bool isArray = value.isArray();

				if (isArray && IsWaveAsset(value[0]))
				{
					for (const auto& wave : value)
					{
						Utils::AppendIfNotPresent(OutWaveAssets, static_cast<uint64_t>(wave.get<int64_t>()));
					}
				}
				else if (IsWaveAsset(value))
				{
					Utils::AppendIfNotPresent(OutWaveAssets, static_cast<uint64_t>(value.get<int64_t>()));
				}
			}
		}
	};

	//==============================================================================
	bool ParseGraph(GraphGeneratorOptions& options, const Ref<Prototype>& outSoundGraph, std::vector<UUID>& waveAssets)
	{
		Parser parser{ options, outSoundGraph };
		
		const bool success = parser.Run();
		if (success)
		{
			waveAssets = parser.OutWaveAssets;
		}

		return success;
	}

	Ref<Prototype> ConstructPrototype(GraphGeneratorOptions options, std::vector<UUID>& waveAssetsToLoad)
	{
		if (options.Name.empty()) return nullptr;

		// TODO: validate name? We must not have repeating names, they are use as key to cache files

		Ref<Prototype> prototype = Ref<Prototype>::Create();
		prototype->DebugName = options.Name;
		prototype->ID = UUID(); // TODO: should this be passed in with options?

		if (ParseGraph(options, prototype, waveAssetsToLoad))
		{
			// At this state the Graph is constructed but not initialized

			// TODO: cache constructed prototype
			if (options.Cache)
			{
				options.Cache->StorePrototype(options.Name.c_str(), *prototype);
				options.Graph->CachedPrototype = options.Cache->GetFileForKey(options.Name.c_str());
			}

			return prototype;
		}

		return nullptr;
	}

	//==============================================================================
	Ref<SoundGraph> CreateInstance(const Ref<Prototype>& prototype)
	{
		AL_CORE_ASSERT(prototype);

		Ref<SoundGraph> instance = Ref<SoundGraph>::Create(prototype->DebugName, prototype->ID /*UUID()*/);

		instance->Nodes.reserve(prototype->Nodes.size());

		// Construct IO
		for (const Prototype::Endpoint& inStream : prototype->Inputs)
		{
			instance->AddGraphInputStream(inStream.EndpointID, choc::value::Value(inStream.DefaultValue));
		}
		for (const Prototype::Endpoint& outStream : prototype->Outputs)
		{
			// TODO: add support for other types of output streams, not just float
			instance->AddGraphOutputStream(outStream.EndpointID);
			instance->OutputChannelIDs.push_back(outStream.EndpointID);
		}

		// Construct Nodes
		for (const Prototype::Node& node : prototype->Nodes)
		{
			instance->AddNode(Factory::Create(node.NodeTypeID, node.ID));

			const auto& newNode = instance->Nodes.back();

			// Default input values
			for (const Prototype::Endpoint& inputValuePlug : node.DefaultValuePlugs)
			{
				newNode->DefaultValuePlugs.emplace_back(new StreamWriter(newNode->InValue(inputValuePlug.EndpointID),
				                                                         choc::value::Value(inputValuePlug.DefaultValue),
				                                                         inputValuePlug.EndpointID));
			}
		}

		// Construct Connections
		for (const auto& connection : prototype->Connections)
		{
			const auto& source = connection.Source;
			const auto& dest = connection.Destination;

			switch (connection.Type)
			{
				case Prototype::Connection::NodeValue_NodeValue:
				{
					instance->AddValueConnection(source.NodeID, source.EndpointID, dest.NodeID, dest.EndpointID);
					break;
				}
				case Prototype::Connection::NodeEvent_NodeEvent:
				{
					instance->AddEventConnection(source.NodeID, source.EndpointID, dest.NodeID, dest.EndpointID);
					break;
				}
				case Prototype::Connection::GraphValue_NodeValue:
				{
					instance->AddInputValueRoute(source.EndpointID, dest.NodeID, dest.EndpointID);
					break;
				}
				case Prototype::Connection::GraphEvent_NodeEvent:
				{
					instance->AddInputEventsRoute(source.EndpointID, dest.NodeID, dest.EndpointID);
					break;
				}
				case Prototype::Connection::NodeValue_GraphValue:
				{
					instance->AddToGraphOutputConnection(source.NodeID, source.EndpointID, dest.EndpointID);
					break;
				}
				case Prototype::Connection::NodeEvent_GraphEvent:
				{
					instance->AddToGraphOutEventConnection(source.NodeID, source.EndpointID, dest.EndpointID);
					break;
				}
				default:
				{
					AL_CORE_ASSERT(false);
					break;
				}
			}
		}

		/*
			To clone a graph we need:

				IO
					1) Input Identifier and default value
					2) Output Identifier and (in the future) value type

				Nodes
					1) MakeEmptyCopy function
					2) DefaultValuePlugs
						- InValue Identifier
						- default value

				Connections
					1) Vector of SoundGraph::Connections

				Call to Init() graph should probably be done after construction
				Validate() graph
		*/

		return instance;
	}
}
