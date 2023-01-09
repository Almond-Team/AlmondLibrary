#include "alpch.h"
#include "Serialization.h"

#include "Almond/Core/Logger/Assert.h"

#include <bitset>
#include <fstream>

namespace Almond
{
	using namespace Almond;
	using namespace Core;
	using namespace ObjectModel;


	Root::Root() : Name("Unknown"), NameLength(0), Wrapper(0), Size(sizeof(NameLength) + sizeof(Wrapper) + sizeof(Size))
	{
		AL_CORE_ASSERT(Utils::IsLittleEndian(), "Your computer memory does not support little-endian byte order of data")
	}

	void Root::SetName(const std::string& name)
	{
		Name = name;
		NameLength = static_cast<uint16_t>(name.length());
		Size += NameLength;
	}


	Primitive::Primitive()
	{
		Size += sizeof(Type);
	}

	void Primitive::Pack(std::vector<int8_t>* buffer, uint16_t* iterator)
	{
		Encode<std::string>(buffer, iterator, Name);
		Encode<uint16_t>(buffer, iterator, NameLength);
		Encode<uint8_t>(buffer, iterator, Wrapper);
		Encode<uint8_t>(buffer, iterator, Type);
		Encode<int8_t>(buffer, iterator, *Data);
		Encode<uint32_t>(buffer, iterator, Size);
	}


	Array::Array()
	{
		Size += sizeof(Type) + sizeof(Count);
	}

	void Array::Pack(std::vector<int8_t>* buffer, uint16_t* iterator)
	{
		Encode<std::string>(buffer, iterator, Name);
		Encode<uint16_t>(buffer, iterator, NameLength);
		Encode<uint8_t>(buffer, iterator, Wrapper);
		Encode<uint8_t>(buffer, iterator, Type);
		Encode<uint32_t>(buffer, iterator, Count);
		Encode<int8_t>(buffer, iterator, *Data);
		Encode<uint32_t>(buffer, iterator, Size);
	}

	Object::Object(const std::string& name)
	{
		SetName(name);
		Wrapper = static_cast<uint8_t>(Wrapper::OBJECT);
		Size += sizeof(Count);
		// Count = Entities.size();
		// uint16_t iterator = 0;

		// Core::template Encode<std::string>(obj->Data, &iterator, value);
	}

	Root* Object::FindByName(const std::string& name)
	{
		for (const auto entity : Entities)
		{
			if (entity->GetName() == name)
			{
				return entity;
			}
		}
		AL_CORE_WARN("No as such entity with name {0}", Name);
		return nullptr;
	}

	void Object::AddEntity(Root* entity)
	{
		Entities.push_back(entity);
		Count++;
		Size += entity->GetSize();
	}

	void Object::Pack(std::vector<int8_t>* buffer, uint16_t* iterator)
	{
		Encode<std::string>(buffer, iterator, Name);
		Encode<uint16_t>(buffer, iterator, NameLength);
		Encode<uint8_t>(buffer, iterator, Wrapper);
		Encode<uint16_t>(buffer, iterator, Count);

		for (const auto entity : Entities)
		{
			entity->Pack(buffer, iterator);
		}

		Encode<uint32_t>(buffer, iterator, Size);
	}


	bool Utils::IsLittleEndian()
	{
		const int8_t a = 5;
		const auto result = std::bitset<8>(a).to_string();
		if (result.back() == '1') return true;
		return false;
	}

	void Utils::Save(const char* file, const std::vector<int8_t>& buffer)
	{
		std::ofstream out;
		out.open(file);

		for (const auto i : buffer)
		{
			out << i;
		}

		out.close();
	}

	void Utils::RetrieveAndSave(ObjectModel::Root* root)
	{
		uint16_t iterator = 0;
		std::vector<int8_t> buffer(root->GetSize());
		const auto name = root->GetName().substr(0, root->GetName().length()).append(".hex"); // extension
		root->Pack(&buffer, &iterator);
		Save(name.c_str(), buffer);
	}

	
}
