#include "alpch.h"
#include "SoundGraphPrototype.h"

namespace Almond::SoundGraph
{
    void Prototype::Endpoint::Serialize(StreamWriter* writer, const Endpoint& endpoint)
    {
        writer->WriteRaw(static_cast<uint32_t>(endpoint.EndpointID));

        Serialization::ValueSerializer wrapper;
        endpoint.DefaultValue.serialise(wrapper);
        writer->WriteArray(wrapper.Data);
    }

    void Prototype::Endpoint::Deserialize(StreamReader* reader, Endpoint& endpoint)
    {
        uint32_t id;
        reader->ReadRaw(id);
        endpoint.EndpointID = id;

        std::vector<uint8_t> data;
        reader->ReadArray(data);
        auto inputData = choc::value::InputData{ data.data(), data.data() + data.size() };
        endpoint.DefaultValue = choc::value::Value::deserialise(inputData);
    }

    void Prototype::Serialize(StreamWriter* writer, const Prototype& prototype)
    {
        Serialization::Serialize(writer, prototype);
    }

    void Prototype::Deserialize(StreamReader* reader, Prototype& prototype)
    {
        Serialization::Deserialize(reader, prototype);
    }

    void Prototype::Connection::Serialize(StreamWriter* writer, const Connection& endpoint)
    {
        AL_CORE_ASSERT(false);
    }

    void Prototype::Connection::Deserialize(StreamReader* reader, Connection& endpoint)
    {
        AL_CORE_ASSERT(false);

    }

    void Prototype::Node::Serialize(StreamWriter* writer, const Node& endpoint)
    {
        AL_CORE_ASSERT(false);

    }

    void Prototype::Node::Deserialize(StreamReader* reader, Node& endpoint)
    {
        AL_CORE_ASSERT(false);

    }

<<<<<<< HEAD
}
=======
} // namespace Hazel::SoundGraph
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
