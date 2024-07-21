#pragma once
#include "Almond/Core/UUID.h"
#include "Almond/Core/Identifier.h"
#include "containers/choc_Value.h"

#include "Almond/Serialization/SerializationImpl.h"

namespace Almond
{
    class StreamWriter;
    class StreamReader;
}

namespace Almond::SoundGraph
{
    //==============================================================================
    /// SoundGraph Prototype, used to construct instances of SoundGraph for playback
    struct Prototype : RefCounted
    {
        std::string DebugName;
        UUID ID;

        struct Endpoint
        {
            Identifier EndpointID;
            choc::value::Value DefaultValue;

            Endpoint(const Identifier& ID, const choc::value::ValueView& defaultValue)
                : EndpointID(ID), DefaultValue(defaultValue)
            {
            }

            Endpoint()
                : EndpointID(0), DefaultValue()
            {
            }

            static void Serialize(StreamWriter* writer, const Endpoint& endpoint);
            static void Deserialize(StreamReader* reader, Endpoint& endpoint);
        };

        //==============================================================================
        /// Graph IO
        std::vector<Endpoint> Inputs, Outputs;

        // TODO: this should be removed and output channels should have hardcoded ids
        std::vector<Identifier> OutputChannelIDs;

        std::vector<Endpoint> LocalVariablePlugs;

        //==============================================================================
        /// Nodes
        struct Node
        {
            Identifier NodeTypeID; // Used to call Factory to create the right node type
            UUID ID;
            std::vector<Endpoint> DefaultValuePlugs;

            Node(const Identifier& typeID, const UUID& uniqueID) : NodeTypeID(typeID), ID(uniqueID)
            {
            }

            Node() : NodeTypeID(0), ID(0)
            {
            }

            static void Serialize(StreamWriter* writer, const Node& endpoint);
            static void Deserialize(StreamReader* reader, Node& endpoint);
        };

        std::vector<Node> Nodes;

        //==============================================================================
        /// Connections
        struct Connection
        {
            enum EType
            {
                NodeValue_NodeValue = 0,
                NodeEvent_NodeEvent = 1,
                GraphValue_NodeValue = 2,
                GraphEvent_NodeEvent = 3,
                NodeValue_GraphValue = 4,
                NodeEvent_GraphEvent = 5,
                LocalVariable_NodeValue = 6,
            };

            struct Endpoint
            {
                UUID NodeID;
                Identifier EndpointID;
            };

            Endpoint Source, Destination;
            EType Type;

            Connection(Endpoint&& source, Endpoint&& destination, EType connectionType)
                : Source(source), Destination(destination), Type(connectionType)
            {
            }

            Connection()
                : Source{0, 0}, Destination{0, 0}, Type(NodeValue_NodeValue)
            {
            }

            static void Serialize(StreamWriter* writer, const Connection& endpoint);
            static void Deserialize(StreamReader* reader, Connection& endpoint);
        };

        // Used to create a copy of the graph
        std::vector<Connection> Connections;

        static void Serialize(StreamWriter* writer, const Prototype& prototype);
        static void Deserialize(StreamReader* reader, Prototype& prototype);
    };
} // namspace Almond::SoundGraph

using Prototype = Almond::SoundGraph::Prototype;

SERIALIZABLE(Prototype,
             &Prototype::DebugName,
             &Prototype::ID,
             &Prototype::Inputs,
             &Prototype::Outputs,
             &Prototype::OutputChannelIDs,
             &Prototype::LocalVariablePlugs,
             &Prototype::Nodes,
             &Prototype::Connections);

SERIALIZABLE(Prototype::Node,
             &Prototype::Node::NodeTypeID,
             &Prototype::Node::ID,
             &Prototype::Node::DefaultValuePlugs);

namespace Almond::Serialization
{
    using PEndpoint = Prototype::Endpoint;

    struct ValueSerializer
    {
        std::vector<uint8_t> Data;

        void write(const void* data, size_t size)
        {
            Data.insert(Data.end(), static_cast<const uint8_t*>(data), static_cast<const uint8_t*>(data) + size);
        }
    };
#if 1
    namespace Impl
    {
        //=============================================================================
        // Serialization
        template <>
        AL_EXPLICIT_STATIC bool SerializeImpl(StreamWriter* writer, const choc::value::Value& v)
        {
            struct ValueSerializer wrapper;
            v.serialise(wrapper);

            writer->WriteArray(wrapper.Data);
            return true;
        }


        template <>
        AL_EXPLICIT_STATIC bool SerializeImpl(StreamWriter* writer, const Prototype::Connection& v)
        {
            writer->WriteRaw(v);
            return true;
        }

        //=============================================================================
        // Deserialization

        template <>
        AL_EXPLICIT_STATIC bool DeserializeImpl(StreamReader* reader, choc::value::Value& v)
        {
            std::vector<uint8_t> data;
            reader->ReadArray(data);
            choc::value::InputData inputData{data.data(), data.data() + data.size()};
            v = choc::value::Value::deserialise(inputData);
            return true;
        }

        template <>
        AL_EXPLICIT_STATIC bool DeserializeImpl(StreamReader* reader, Prototype::Connection& v)
        {
            reader->ReadRaw(v);
            return true;
        }
    } // namespace Impl
#endif
} // namespace Almond::Type
