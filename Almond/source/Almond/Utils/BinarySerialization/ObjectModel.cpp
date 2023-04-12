#include "alpch.h"
#include "ObjectModel.h"

#include "Almond/Core/Logger/Assert.h"

namespace Almond
{
	namespace ObjectModel
	{
		uint8_t Root::m_Wrapper = 0;

		Root::Root()
			: m_Name("Unknown"), m_NameLength(0), m_Size(sizeof(m_NameLength) + sizeof(m_Wrapper) + sizeof(m_Size))
		{
			AL_CORE_ASSERT(Code::Utils::IsLittleEndian(), "Your computer memory does not support little-endian byte order of data")
		}

		void Root::SetName(const std::string& name) const
		{
			this->m_Name = name;
			m_NameLength = static_cast<uint16_t>(name.length());
			m_Size += m_NameLength;
		}



		Primitive::Primitive()
		{
			m_Size += sizeof(m_Type);
		}

		void Primitive::Pack(std::vector<uint8_t>& buffer, uint16_t& iterator)
		{
			Code::Encode<uint8_t>(buffer, iterator, m_Wrapper);
			Code::Encode<std::string>(buffer, iterator, m_Name);
			Code::Encode<uint16_t>(buffer, iterator, m_NameLength);
			Code::Encode<uint8_t>(buffer, iterator, m_Type);
			Code::Encode<uint8_t>(buffer, iterator, *m_Data);
			Code::Encode<uint32_t>(buffer, iterator, m_Size);
		}

		Ref<Primitive> Primitive::Unpack(const std::vector<uint8_t>& buffer, uint16_t& iterator)
		{
			Ref<Primitive> p;

			p->m_Wrapper = Code::Decode<uint8_t>(buffer, iterator);
			p->m_Name = Code::Decode<std::string>(buffer, iterator);
			p->m_NameLength = Code::Decode<uint16_t>(buffer, iterator);
			p->m_Type = Code::Decode<uint8_t>(buffer, iterator);
			p->m_Data = new std::vector<uint8_t>(Meta::GetTypeSize(static_cast<Meta::Type>(p->m_Type)));
			Code::Decode(buffer, iterator, *p->m_Data);
			p->m_Size = Code::Decode<uint32_t>(buffer, iterator);

			return p;
		}

		std::vector<uint8_t> Primitive::GetData() const
		{
			return *m_Data;
		}



		Array::Array()
		{
			m_Size += sizeof(m_Type) + sizeof(m_Count);
		}

		void Array::Pack(std::vector<uint8_t>& buffer, uint16_t& iterator)
		{
			Code::Encode<uint8_t>(buffer, iterator, m_Wrapper);
			Code::Encode<std::string>(buffer, iterator, m_Name);
			Code::Encode<uint16_t>(buffer, iterator, m_NameLength);
			Code::Encode<uint8_t>(buffer, iterator, m_Type);
			Code::Encode<uint32_t>(buffer, iterator, m_Count);
			Code::Encode<uint8_t>(buffer, iterator, *m_Data);
			Code::Encode<uint32_t>(buffer, iterator, m_Size);
		}

		Ref<Array> Array::Unpack(const std::vector<uint8_t>& buffer, uint16_t& iterator)
		{
			Ref<Array> arr;

			arr->m_Wrapper = Code::Decode<uint8_t>(buffer, iterator);
			arr->m_Name = Code::Decode<std::string>(buffer, iterator);
			arr->m_NameLength = Code::Decode<uint16_t>(buffer, iterator);
			arr->m_Type = Code::Decode<uint8_t>(buffer, iterator);
			arr->m_Count = Code::Decode<uint32_t>(buffer, iterator);
			if (m_Wrapper == static_cast<uint8_t>(Meta::Wrapper::ARRAY))
			{
				arr->m_Data = new std::vector<uint8_t>(Meta::GetTypeSize(static_cast<Meta::Type>(arr->m_Type)) * arr->m_Count);
			}
			if (m_Wrapper == static_cast<uint8_t>(Meta::Wrapper::STRING))
			{
				arr->m_Data = new std::vector<uint8_t>(arr->m_Count);
			}
			Code::Decode(buffer, iterator, *arr->m_Data);
			arr->m_Size = Code::Decode<uint32_t>(buffer, iterator);

			return arr;
		}

		// Array Array::UnpackA(const std::vector<uint8_t>& buffer, uint16_t& iterator)
		// {
		// 	Array arr;
		//
		// 	arr.m_Wrapper = Code::Decode<uint8_t>(buffer, iterator);
		// 	arr.m_Name = Code::Decode<std::string>(buffer, iterator);
		// 	arr.m_NameLength = Code::Decode<uint16_t>(buffer, iterator);
		// 	arr.m_Type = Code::Decode<uint8_t>(buffer, iterator);
		// 	arr.m_Count = Code::Decode<uint32_t>(buffer, iterator);
		// 	arr.m_Data = new std::vector<uint8_t>(Meta::GetTypeSize(static_cast<Meta::Type>(arr.m_Type)) * arr.m_Count);
		// 	Code::Decode(buffer, iterator, *arr.m_Data);
		// 	arr.m_Size = Code::Decode<uint32_t>(buffer, iterator);
		//
		// 	return arr;
		// }
		//
		// Array Array::UnpackS(const std::vector<uint8_t>& buffer, uint16_t& iterator)
		// {
		// 	Array str;
		//
		// 	str.m_Wrapper = Code::Decode<uint8_t>(buffer, iterator);
		// 	str.m_Name = Code::Decode<std::string>(buffer, iterator);
		// 	str.m_NameLength = Code::Decode<uint16_t>(buffer, iterator);
		// 	str.m_Type = Code::Decode<uint8_t>(buffer, iterator);
		// 	str.m_Count = Code::Decode<uint32_t>(buffer, iterator);
		// 	str.m_Data = new std::vector<uint8_t>(str.m_Count);
		// 	Code::Decode(buffer, iterator, *str.m_Data);
		// 	str.m_Size = Code::Decode<uint32_t>(buffer, iterator);
		//
		// 	return str;
		// }
	}
}