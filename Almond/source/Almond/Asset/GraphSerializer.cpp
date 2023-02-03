#include "alpch.h"
#include "GraphSerializer.h"

#include "Almond/Editor/NodeGraphEditor/NodeGraphAsset.h"
#include "Almond/Asset/AssetManager.h"

#include "Almond/Utils/YAMLSerializationHelpers.h"
#include "Almond/Utils/SerializationMacros.h"

#include "choc/text/choc_JSON.h"

#include "Almond/Audio/SoundGraph/Utils/SoundGraphCache.h"

static constexpr auto MAX_NUM_CACHED_GRAPHS = 256; // TODO: get this value from somewhere reasonable

namespace Almond
{
	static std::string PinTypeToString(PinType pinType)
	{
		switch (pinType)
		{
		default:
		case PinType::Flow:     return "Flow";
		case PinType::Bool:     return "Bool";
		case PinType::Int:      return "Int";
		case PinType::Float:    return "Float";
		case PinType::Audio:    return "Audio";
		case PinType::String:   return "String";
		case PinType::Object:   return "Object";
		case PinType::Function: return "Function";
		case PinType::Delegate: return "Delegate";
		}
	}

	static PinType PinTypeFromString(const std::string_view& pinTypeStr)
	{
		if (pinTypeStr == "Flow")     return PinType::Flow;
		if (pinTypeStr == "Bool")     return PinType::Bool;
		if (pinTypeStr == "Int")      return PinType::Int;
		if (pinTypeStr == "Float")    return PinType::Float;
		if (pinTypeStr == "Audio")    return PinType::Audio;
		if (pinTypeStr == "String")   return PinType::String;
		if (pinTypeStr == "Object")   return PinType::Object;
		if (pinTypeStr == "Function") return PinType::Function;
		if (pinTypeStr == "Delegate") return PinType::Delegate;
	}

	static std::string StorageKindToString(StorageKind storageKind)
	{
		switch (storageKind)
		{
			default:
			case StorageKind::Value:    return "Value";
			case StorageKind::Array:    return "Array";
		}
	}

	static StorageKind StorageKindFromString(const std::string_view& nodeTypeStr)
	{
		if (nodeTypeStr == "Value") return StorageKind::Value;
		if (nodeTypeStr == "Array") return StorageKind::Array;
	}

	// Defines how a node is drawn
	static std::string NodeTypeToString(NodeType nodeType)
	{
		switch (nodeType)
		{
			default:
			case NodeType::Simple:    return "Simple";
			case NodeType::Blueprint: return "Blueprint";
			case NodeType::Comment:   return "Comment";
		}
	}

	static NodeType NodeTypeFromString(const std::string_view& nodeTypeStr)
	{
		if (nodeTypeStr == "Simple")    return NodeType::Simple;
		if (nodeTypeStr == "Blueprint") return NodeType::Blueprint;
		if (nodeTypeStr == "Comment")   return NodeType::Comment;
	}

	void DefaultGraphSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
	{
		// TODO: abstract this, maybe custom graph serializers could call static SerializeDefault()
		//		method and pass in Nodes, Links and Graph State as arguments
		Ref<SoundGraphAsset> graph = asset.As<SoundGraphAsset>();

		YAML::Emitter out;

		out << YAML::BeginMap; // Nodes, Links, Graph State
		
		//============================================================
		/// Nodes

		SerializeNodes(out, graph->Nodes);

#if 0
		out << YAML::Key << "Nodes" << YAML::Value;
		out << YAML::BeginSeq;
		for (auto& node : graph->Nodes)
		{
			out << YAML::BeginMap; // node

			const ImVec4& nodeCol = node.Color.Value;
			const ImVec2& nodeSize = node.Size;
			const glm::vec4 nodeColOut(nodeCol.x, nodeCol.y, nodeCol.z, nodeCol.w);
			const glm::vec2 nodeSizeOut(nodeSize.x, nodeSize.y);

			AL_SERIALIZE_PROPERTY(ID, node.ID, out);
			AL_SERIALIZE_PROPERTY(Category, node.Category, out);
			AL_SERIALIZE_PROPERTY(Name, node.Name, out);
			AL_SERIALIZE_PROPERTY(Color, nodeColOut, out);
			AL_SERIALIZE_PROPERTY(Type, NodeTypeToString(node.Type), out);
			AL_SERIALIZE_PROPERTY(Size, nodeSizeOut, out);
			AL_SERIALIZE_PROPERTY(Location, node.State, out);
			
			out << YAML::Key << "Inputs" << YAML::BeginSeq;
			for (auto& in : node.Inputs)
			{
				out << YAML::BeginMap; // in
				AL_SERIALIZE_PROPERTY(ID, in.ID, out);
				AL_SERIALIZE_PROPERTY(Name, in.Name, out);
				AL_SERIALIZE_PROPERTY(Type, PinTypeToString(in.Type), out);
				AL_SERIALIZE_PROPERTY(Storage, StorageKindToString(in.Storage), out);
				AL_SERIALIZE_PROPERTY(Value, choc::json::toString(in.Value), out);
				out << YAML::EndMap; // in
			}
			out << YAML::EndSeq; // Inputs

			out << YAML::Key << "Outputs" << YAML::BeginSeq;
			for (auto& outp : node.Outputs)
			{
				out << YAML::BeginMap; // outp
				AL_SERIALIZE_PROPERTY(ID, outp.ID, out);
				AL_SERIALIZE_PROPERTY(Name, outp.Name, out);
				AL_SERIALIZE_PROPERTY(Type, PinTypeToString(outp.Type), out);
				AL_SERIALIZE_PROPERTY(Storage, StorageKindToString(outp.Storage), out);
				AL_SERIALIZE_PROPERTY(Value, choc::json::toString(outp.Value), out);
				out << YAML::EndMap; // outp
			}
			out << YAML::EndSeq; // Outputs

			out << YAML::EndMap; // node
		}
		out << YAML::EndSeq; // Nodes
#endif

		//============================================================
		/// Links

		SerializeLinks(out, graph->Links);

#if 0
		out << YAML::Key << "Links" << YAML::Value;
		out << YAML::BeginSeq;
		for (auto& link : graph->Links)
		{
			out << YAML::BeginMap; // link

			const auto& col = link.Color.Value;
			const glm::vec4 colOut(col.x, col.y, col.z, col.w);

			AL_SERIALIZE_PROPERTY(ID, link.ID, out);
			AL_SERIALIZE_PROPERTY(StartPinID, link.StartPinID, out);
			AL_SERIALIZE_PROPERTY(EndPinID, link.EndPinID, out);
			AL_SERIALIZE_PROPERTY(Color, colOut, out);
			
			out << YAML::EndMap; // link
		}
		out << YAML::EndSeq; // Links
#endif

		//============================================================
		/// Graph State

		AL_SERIALIZE_PROPERTY(GraphState, graph->GraphState, out);

		out << YAML::EndMap; // Nodes, Links, Graph State

		// Out
		std::ofstream fout(AssetManager::GetFileSystemPath(metadata));
		fout << out.c_str();
	}

	bool DefaultGraphSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		const std::ifstream stream(AssetManager::GetFileSystemPath(metadata));
		if (!stream.is_open()) return false;

		std::stringstream strStream;
		strStream << stream.rdbuf();

		YAML::Node data = YAML::Load(strStream.str());

		auto graph = Ref<SoundGraphAsset>::Create();
	
		//============================================================
		/// Nodes

		TryLoadNodes(data, graph->Nodes);
#if 0
		for (auto& node : data["Nodes"])
		{
			UUID nodeID;
			std::string nodeCategory;
			std::string nodeName;
			std::string location;
			std::string nodeType;
			glm::vec4 nodeCol;
			glm::vec2 nodeS;

			AL_DESERIALIZE_PROPERTY(ID, nodeID, node, uint64_t(0));
			AL_DESERIALIZE_PROPERTY(Category, nodeCategory, node, std::string());
			AL_DESERIALIZE_PROPERTY(Name, nodeName, node, std::string());
			AL_DESERIALIZE_PROPERTY(Color, nodeCol, node, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
			AL_DESERIALIZE_PROPERTY(Type, nodeType, node, std::string());
			AL_DESERIALIZE_PROPERTY(Size, nodeS, node, glm::vec2());
			AL_DESERIALIZE_PROPERTY(Location, location, node, std::string());

			auto& newNode = graph->Nodes.emplace_back(nodeID, nodeName.c_str());
			newNode.Category = nodeCategory;
			newNode.State = location;
			newNode.Color = ImColor(nodeCol.x, nodeCol.y, nodeCol.z, nodeCol.w);
			newNode.Type = NodeTypeFromString(nodeType);
			newNode.Size = ImVec2 (nodeS.x, nodeS.y);

			if (node["Inputs"])
			{
				for (auto& in : node["Inputs"])
				{
					UUID ID;
					std::string pinName;
					std::string valueStr;
					std::string pinType;
					std::string pinStorage;

					AL_DESERIALIZE_PROPERTY(ID, ID, in, uint64_t(0));
					AL_DESERIALIZE_PROPERTY(Name, pinName, in, std::string());
					AL_DESERIALIZE_PROPERTY(Type, pinType, in, std::string());
					AL_DESERIALIZE_PROPERTY(Storage, pinStorage, in, std::string());
					AL_DESERIALIZE_PROPERTY(Value, valueStr, in, std::string());
					
					bool isCustomValueType = choc::text::contains(valueStr, "Value");
					
					auto parseCustomValueType = [] (const std::string& valueString) -> choc::value::Value
					{
						choc::value::Value value = choc::json::parse(valueString);
						
						if (value["TypeName"].isVoid())
						{
							AL_CORE_ASSERT(false, "Failed to deserialize custom value type, missing \"TypeName\" property.");
							return {};
						}

						choc::value::Value customObject = choc::value::createObject(value["TypeName"].get<std::string>());
						if (value.isObject())
						{
							for (uint32_t i = 0; i < value.size(); i++)
							{
								choc::value::MemberNameAndValue nameValue = value.getObjectMemberAt(i);
								customObject.addMember(nameValue.name, nameValue.value);
							}
						}
						else
						{
							AL_CORE_ASSERT(false, "Failed to load custom value type. It must be serialized as object.")
						}

						return customObject;
					};

					newNode.Inputs.emplace_back(ID, pinName.c_str(),
												PinTypeFromString(pinType),
												StorageKindFromString(pinStorage),
												isCustomValueType ? parseCustomValueType(valueStr) : choc::json::parseValue(valueStr))
												.Kind = PinKind::Input;
				}
			}

			if (node["Outputs"])
			{
				for (auto& out : node["Outputs"])
				{
					UUID ID;
					std::string pinName;
					std::string valueStr;
					std::string pinType;
					std::string pinStorage;

					AL_DESERIALIZE_PROPERTY(ID, ID, out, uint64_t(0));
					AL_DESERIALIZE_PROPERTY(Name, pinName, out, std::string());
					AL_DESERIALIZE_PROPERTY(Type, pinType, out, std::string());
					AL_DESERIALIZE_PROPERTY(Storage, pinStorage, out, std::string());
					AL_DESERIALIZE_PROPERTY(Value, valueStr, out, std::string());

					newNode.Outputs.emplace_back(ID, pinName.c_str(),
												PinTypeFromString(pinType),
												StorageKindFromString(pinStorage),
												choc::json::parseValue(valueStr))
												.Kind = PinKind::Output;
				}
			}
		}
#endif

		//============================================================
		/// Links

		TryLoadLinks(data, graph->Links);
#if 0
		for (auto& link : data["Links"])
		{
			UUID ID;
			UUID StartPinID;
			UUID EndPinID;
			glm::vec4 Color;

			AL_DESERIALIZE_PROPERTY(ID, ID, link, uint64_t(0));
			AL_DESERIALIZE_PROPERTY(StartPinID, StartPinID, link, uint64_t(0));
			AL_DESERIALIZE_PROPERTY(EndPinID, EndPinID, link, uint64_t(0));
			AL_DESERIALIZE_PROPERTY(Color, Color, link, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

			graph->Links.emplace_back(ID, StartPinID, EndPinID)
									 .Color = ImColor(Color.x, Color.y, Color.z, Color.w);
		}
#endif

		//============================================================
		/// Graph State

		AL_DESERIALIZE_PROPERTY(GraphState, graph->GraphState, data, std::string());

		asset = graph;
		asset->Handle = metadata.Handle;
		return true;
	}

	void DefaultGraphSerializer::SerializeNodes(YAML::Emitter& out, const std::vector<Node>& nodes)
	{
		out << YAML::Key << "Nodes" << YAML::Value;
		out << YAML::BeginSeq;
		for (const auto& node : nodes)
		{
			out << YAML::BeginMap; // node

			const ImVec4& nodeCol = node.Color.Value;
			const ImVec2& nodeSize = node.Size;
			const glm::vec4 nodeColOut(nodeCol.x, nodeCol.y, nodeCol.z, nodeCol.w);
			const glm::vec2 nodeSizeOut(nodeSize.x, nodeSize.y);

			AL_SERIALIZE_PROPERTY(ID, node.ID, out);
			AL_SERIALIZE_PROPERTY(Category, node.Category, out);
			AL_SERIALIZE_PROPERTY(Name, node.Name, out);
			AL_SERIALIZE_PROPERTY(Color, nodeColOut, out);
			AL_SERIALIZE_PROPERTY(Type, NodeTypeToString(node.Type), out);
			AL_SERIALIZE_PROPERTY(Size, nodeSizeOut, out);
			AL_SERIALIZE_PROPERTY(Location, node.State, out);

			out << YAML::Key << "Inputs" << YAML::BeginSeq;
			for (auto& in : node.Inputs)
			{
				out << YAML::BeginMap; // in
				AL_SERIALIZE_PROPERTY(ID, in.ID, out);
				AL_SERIALIZE_PROPERTY(Name, in.Name, out);
				AL_SERIALIZE_PROPERTY(Type, PinTypeToString(in.Type), out);
				AL_SERIALIZE_PROPERTY(Storage, StorageKindToString(in.Storage), out);
				AL_SERIALIZE_PROPERTY(Value, choc::json::toString(in.Value), out);
				out << YAML::EndMap; // in
			}
			out << YAML::EndSeq; // Inputs

			out << YAML::Key << "Outputs" << YAML::BeginSeq;
			for (auto& outp : node.Outputs)
			{
				out << YAML::BeginMap; // outp
				AL_SERIALIZE_PROPERTY(ID, outp.ID, out);
				AL_SERIALIZE_PROPERTY(Name, outp.Name, out);
				AL_SERIALIZE_PROPERTY(Type, PinTypeToString(outp.Type), out);
				AL_SERIALIZE_PROPERTY(Storage, StorageKindToString(outp.Storage), out);
				AL_SERIALIZE_PROPERTY(Value, choc::json::toString(outp.Value), out);
				out << YAML::EndMap; // outp
			}
			out << YAML::EndSeq; // Outputs

			out << YAML::EndMap; // node
		}
		out << YAML::EndSeq; // Nodes
	}

	void DefaultGraphSerializer::SerializeLinks(YAML::Emitter& out, const std::vector<Link>& links)
	{
		out << YAML::Key << "Links" << YAML::Value;
		out << YAML::BeginSeq;
		for (const auto& link : links)
		{
			out << YAML::BeginMap; // link

			const auto& col = link.Color.Value;
			const glm::vec4 colOut(col.x, col.y, col.z, col.w);

			AL_SERIALIZE_PROPERTY(ID, link.ID, out);
			AL_SERIALIZE_PROPERTY(StartPinID, link.StartPinID, out);
			AL_SERIALIZE_PROPERTY(EndPinID, link.EndPinID, out);
			AL_SERIALIZE_PROPERTY(Color, colOut, out);

			out << YAML::EndMap; // link
		}
		out << YAML::EndSeq; // Links
	}

	void DefaultGraphSerializer::TryLoadNodes(YAML::Node& data, std::vector<Node>& nodes)
	{
		for (auto node : data["Nodes"])
		{
			UUID nodeID;
			std::string nodeCategory;
			std::string nodeName;
			std::string location;
			std::string nodeType;
			glm::vec4 nodeCol;
			glm::vec2 nodeS;

			AL_DESERIALIZE_PROPERTY(ID, nodeID, node, uint64_t(0));
			AL_DESERIALIZE_PROPERTY(Category, nodeCategory, node, std::string());
			AL_DESERIALIZE_PROPERTY(Name, nodeName, node, std::string());
			AL_DESERIALIZE_PROPERTY(Color, nodeCol, node, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
			AL_DESERIALIZE_PROPERTY(Type, nodeType, node, std::string());
			AL_DESERIALIZE_PROPERTY(Size, nodeS, node, glm::vec2());
			AL_DESERIALIZE_PROPERTY(Location, location, node, std::string());

			auto& newNode = nodes.emplace_back(nodeID, nodeName.c_str());
			newNode.Category = nodeCategory;
			newNode.State = location;
			newNode.Color = ImColor(nodeCol.x, nodeCol.y, nodeCol.z, nodeCol.w);
			newNode.Type = NodeTypeFromString(nodeType);
			newNode.Size = ImVec2(nodeS.x, nodeS.y);

			if (node["Inputs"])
			{
				for (auto in : node["Inputs"])
				{
					UUID ID;
					std::string pinName;
					std::string valueStr;
					std::string pinType;
					std::string pinStorage;

					AL_DESERIALIZE_PROPERTY(ID, ID, in, uint64_t(0));
					AL_DESERIALIZE_PROPERTY(Name, pinName, in, std::string());
					AL_DESERIALIZE_PROPERTY(Type, pinType, in, std::string());
					AL_DESERIALIZE_PROPERTY(Storage, pinStorage, in, std::string());
					AL_DESERIALIZE_PROPERTY(Value, valueStr, in, std::string());

					bool isCustomValueType = choc::text::contains(valueStr, "Value");

					auto parseCustomValueType = [](const std::string& valueString) -> choc::value::Value
					{
						const choc::value::Value value = choc::json::parse(valueString);

						if (value["TypeName"].isVoid())
						{
							AL_CORE_ASSERT(false, "Failed to deserialize custom value type, missing \"TypeName\" property.");
							return {};
						}

						choc::value::Value customObject = choc::value::createObject(value["TypeName"].get<std::string>());
						if (value.isObject())
						{
							for (uint32_t i = 0; i < value.size(); i++)
							{
								const choc::value::MemberNameAndValue nameValue = value.getObjectMemberAt(i);
								customObject.addMember(nameValue.name, nameValue.value);
							}
						}
						else
						{
							AL_CORE_ASSERT(false, "Failed to load custom value type. It must be serialized as object.")
						}

						return customObject;
					};

					const PinType type = PinTypeFromString(pinType);
					const StorageKind storage = StorageKindFromString(pinStorage);

					choc::value::Value v = isCustomValueType ? parseCustomValueType(valueStr) : choc::json::parseValue(valueStr);

					// Chock loads int and float values from JSON string as int64 and double,
					// need to converst them back to what wee need
					if (!isCustomValueType)
					{
						if (storage != StorageKind::Array && !v.isString()) // string can be name of connected Graph Input
						{
							switch (type)
							{
								case PinType::Int: v = choc::value::createInt32(v.get<int32_t>()); break;
								case PinType::Float: v = choc::value::createFloat32(v.get<float>()); break;
								default: break;
							}
						}
						else if (storage == StorageKind::Array && v.isArray() && v.size() && !v[0].isString())
						{
							for (auto element : v)
							{
								switch (type)
								{
									case PinType::Int: element = choc::value::createInt32(element.get<int32_t>()); break;
									case PinType::Float: element = choc::value::createFloat32(element.get<float>()); break;
									default: break;
								}
							}
						}
					}

					newNode.Inputs.emplace_back(ID, pinName.c_str(),
												type,
												storage,
												v)
						.Kind = PinKind::Input;
				}
			}

			if (node["Outputs"])
			{
				for (auto out : node["Outputs"])
				{
					UUID ID;
					std::string pinName;
					std::string valueStr;
					std::string pinType;
					std::string pinStorage;

					AL_DESERIALIZE_PROPERTY(ID, ID, out, uint64_t(0));
					AL_DESERIALIZE_PROPERTY(Name, pinName, out, std::string());
					AL_DESERIALIZE_PROPERTY(Type, pinType, out, std::string());
					AL_DESERIALIZE_PROPERTY(Storage, pinStorage, out, std::string());
					AL_DESERIALIZE_PROPERTY(Value, valueStr, out, std::string());

					newNode.Outputs.emplace_back(ID, pinName.c_str(),
												 PinTypeFromString(pinType),
												 StorageKindFromString(pinStorage),
												 choc::json::parseValue(valueStr)) //? what if the output is of the Object type?
						.Kind = PinKind::Output;
				}
			}
		}
	}

	void DefaultGraphSerializer::TryLoadLinks(YAML::Node& data, std::vector<Link>& links)
	{
		for (auto link : data["Links"])
		{
			UUID ID;
			UUID StartPinID;
			UUID EndPinID;
			glm::vec4 Color;

			AL_DESERIALIZE_PROPERTY(ID, ID, link, uint64_t(0));
			AL_DESERIALIZE_PROPERTY(StartPinID, StartPinID, link, uint64_t(0));
			AL_DESERIALIZE_PROPERTY(EndPinID, EndPinID, link, uint64_t(0));
			AL_DESERIALIZE_PROPERTY(Color, Color, link, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

			links.emplace_back(ID, StartPinID, EndPinID)
				.Color = ImColor(Color.x, Color.y, Color.z, Color.w);
		}
	}

	
	//============================================================
	/// SoundGraph Graph Serializer

	SoundGraphGraphSerializer::SoundGraphGraphSerializer()
	{
		m_Cache = CreateScope<SoundGraphCache>(MAX_NUM_CACHED_GRAPHS);
	}

	SoundGraphGraphSerializer::~SoundGraphGraphSerializer() = default;

	void SoundGraphGraphSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
	{
		Ref<SoundGraphAsset> graph = asset.As<SoundGraphAsset>();

		YAML::Emitter out;

		out << YAML::BeginMap; // Nodes, Links, Graph State

		// Nodes
		DefaultGraphSerializer::SerializeNodes(out, graph->Nodes);

		// Links
		DefaultGraphSerializer::SerializeLinks(out, graph->Links);

		// Graph IO
		AL_SERIALIZE_PROPERTY(GraphInputs, graph->GraphInputs.ToJSON(), out);
		AL_SERIALIZE_PROPERTY(GraphOutputs, graph->GraphOutputs.ToJSON(), out);
	
		// Graph State
		AL_SERIALIZE_PROPERTY(GraphState, graph->GraphState, out);

		// Wave Sources
		out << YAML::Key << "Waves" << YAML::Value;
		out << YAML::BeginSeq;
		for (const auto& wave : graph->WaveSources)
		{
			out << YAML::BeginMap; // wave
			{
				AL_SERIALIZE_PROPERTY(WaveAssetHandle, wave, out);
			}
			out << YAML::EndMap; // wave
		}
		out << YAML::EndSeq; // Waves

		//? should probably serialize it as binary
		// Graph Prototype
#if 0
		if (graph->Prototype)
		{
			out << YAML::Key << "Prototype" << YAML::Value;
			out << YAML::BeginMap; // Prototype
		
			const auto& prototype = graph->Prototype;

			AL_SERIALIZE_PROPERTY(PrototypeName, prototype->DebugName, out);
			AL_SERIALIZE_PROPERTY(PrototypeID, prototype->ID, out);

			auto serializeEndpoint = [&out](const SoundGraph::Prototype::Endpoint& endpoint)
			{
				out << YAML::BeginMap; // endpoing
				{
					AL_SERIALIZE_PROPERTY(EndpointID, (uint32_t)endpoint.EndpointID, out);
					AL_SERIALIZE_PROPERTY(DefaultValue, choc::json::toString(endpoint.DefaultValue), out); // TODO: need to store type
				}
				out << YAML::EndMap; // endpoint
			};

			auto serializeSequence = [&out](const char* sequenceName, auto serializationFunction)
			{
				out << YAML::Key << sequenceName << YAML::Value;
				out << YAML::BeginSeq;
				{
					serializationFunction();
				}
				out << YAML::EndSeq; // Inputs
			};

			serializeSequence("Inputs", [&]
			{
				for (const auto& in : prototype->Inputs)
					serializeEndpoint(in); 
			});

			serializeSequence("Outputs", [&]
			{
				for (auto& out : prototype->Outputs)
				{
					serializeEndpoint(out);
				}
			});

			serializeSequence("OutputChannelIDs", [&]
			{
				for (const auto& id : prototype->OutputChannelIDs)
				{
					out << YAML::BeginMap;
					AL_SERIALIZE_PROPERTY(ID, (uint32_t)id, out);
					out << YAML::EndMap;
				}
			});

			serializeSequence("Nodes", [&]
			{
				for (const auto& node : prototype->Nodes)
				{
					out << YAML::BeginMap;
					AL_SERIALIZE_PROPERTY(NodeTypeID, (uint32_t)node.NodeTypeID, out);
					AL_SERIALIZE_PROPERTY(ID, (uint64_t)node.ID, out);

					serializeSequence("DefaultValuePlugs", [&]
					{
						for (const auto& valuePlug : node.DefaultValuePlugs)
						{
							serializeEndpoint(valuePlug);
						}
					});
					out << YAML::EndMap;
				}
			});

			serializeSequence("Connections", [&]
			{
				for (const auto& connection : prototype->Connections)
				{
					out << YAML::BeginMap; // connection
					{
						out << YAML::Key << "Source" << YAML::Value;
						out << YAML::BeginMap; // endpoing
						{
							AL_SERIALIZE_PROPERTY(NodeID, (uint64_t)connection.Source.NodeID, out);
							AL_SERIALIZE_PROPERTY(EndpointID, (uint32_t)connection.Source.EndpointID, out);
						}
						out << YAML::EndMap; // endpoint

						out << YAML::Key << "Destination" << YAML::Value;
						out << YAML::BeginMap; // endpoing
						{
							AL_SERIALIZE_PROPERTY(NodeID, (uint64_t)connection.Destination.NodeID, out);
							AL_SERIALIZE_PROPERTY(EndpointID, (uint32_t)connection.Destination.EndpointID, out);
						}
						out << YAML::EndMap; // endpoint

						AL_SERIALIZE_PROPERTY(Type, (uint32_t)connection.Type, out);
					}
					out << YAML::EndMap; // connection
				} 
			});

			out << YAML::EndMap; // Prototype
		}
#endif
		const std::string pathStr = graph->CachedPrototype.empty() ? std::string("") : graph->CachedPrototype.string();
		AL_SERIALIZE_PROPERTY(CachedPrototype, pathStr, out);

		out << YAML::EndMap; // Nodes, Links, Graph State, Waves, Prototype

		// Out
		std::ofstream fout(AssetManager::GetFileSystemPath(metadata));
		fout << out.c_str();
	}

	bool SoundGraphGraphSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		std::ifstream stream(AssetManager::GetFileSystemPath(metadata));
		if (!stream.is_open()) return false;

		std::stringstream strStream;
		strStream << stream.rdbuf();

		YAML::Node data = YAML::Load(strStream.str());

		auto graph = Ref<SoundGraphAsset>::Create();
		
		// Nodes
		DefaultGraphSerializer::TryLoadNodes(data, graph->Nodes);

		// Links
		DefaultGraphSerializer::TryLoadLinks(data, graph->Links);

		// Graph IO
		std::string graphInputsJSON;
		std::string graphOutputsJSON;
		AL_DESERIALIZE_PROPERTY(GraphInputs, graphInputsJSON, data, std::string());
		AL_DESERIALIZE_PROPERTY(GraphOutputs, graphOutputsJSON, data, std::string());
		if (!graphInputsJSON.empty())
		{
			graph->GraphInputs = Utils::PropertySet::FromExternalValue(choc::json::parse(graphInputsJSON)); //? this might be deserializing floats into doubles and ints into int64
		}
		if (!graphOutputsJSON.empty())
		{
			graph->GraphOutputs = Utils::PropertySet::FromExternalValue(choc::json::parse(graphOutputsJSON));
		}

		// Graph State
		AL_DESERIALIZE_PROPERTY(GraphState, graph->GraphState, data, std::string());

		// Wave Sources
		for (auto wave : data["Waves"])
		{
			UUID ID;

			AL_DESERIALIZE_PROPERTY(WaveAssetHandle, ID, wave, uint64_t(0));
			graph->WaveSources.push_back(ID);
		}

		// Graph Prototype
		AL_DESERIALIZE_PROPERTY(CachedPrototype, graph->CachedPrototype, data, std::string());

		if (!graph->CachedPrototype.empty() && !graph->Prototype)
		{
			// TODO: need to set new cache directory when new library is loaded
			const std::filesystem::path cacheDirectory = Library::GetCacheDirectory() / "SoundGraph";
			m_Cache->SetCacheDirectory(cacheDirectory);

			const std::string name = metadata.FilePath.stem().string();
			graph->Prototype = m_Cache->ReadPrototype(name.c_str());
		}

		//? Temprorary hack. If we've compiled graph in Editor, we want to keep Prototyp alive to play in editor
		// this is for just compiled assets
		if (asset && !graph->Prototype)
		{
			if (Ref<SoundGraph::Prototype> prototype = asset.As<SoundGraphAsset>()->Prototype)
			{
				graph->Prototype = prototype;
			}
		}

		asset = graph;
		asset->Handle = metadata.Handle;
		return true;
	}
<<<<<<< HEAD
}
=======
} // namespace Hazel
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
