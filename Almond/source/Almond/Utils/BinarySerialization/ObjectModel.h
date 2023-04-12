#pragma once

#include "Meta.h"
#include "Code.h"

#include <iostream>
#include <string>
#include <vector>
#include <memory>

namespace Almond
{
	namespace ObjectModel
	{
		class Root : public RefCounted
		{
		public:
			Root();

			[[nodiscard]] uint32_t GetSize() const { return m_Size; }
			void SetName(const std::string& name) const;
			[[nodiscard]] std::string GetName() const { return m_Name; }

			virtual void Pack(std::vector<uint8_t>& buffer, uint16_t& iterator) = 0;

		public:
			static uint8_t m_Wrapper;

		protected:
			mutable std::string m_Name;
			mutable uint16_t m_NameLength;
			mutable uint32_t m_Size;
		};

		class Primitive : public Root
		{
		public:
			template<typename T>
			static Ref<Primitive> Create(const std::string& name, Meta::Type type, T value)
			{
				Ref<Primitive> p = Ref<Primitive>();
				p->SetName(name);
				p->m_Wrapper = static_cast<uint8_t>(Meta::Wrapper::PRIMITIVE);
				p->m_Type = static_cast<uint8_t>(type);
				p->m_Data = new std::vector<uint8_t>(sizeof(value));
				p->m_Size += static_cast<uint32_t>(p->m_Data->size());
				uint16_t iterator = 0;
				Code::template Encode<T>(*p->m_Data, iterator, value);

				return p;
			}

			virtual void Pack(std::vector<uint8_t>& buffer, uint16_t& iterator) override;
			static Ref<Primitive> Unpack(const std::vector<uint8_t>& buffer, uint16_t& iterator);

			[[nodiscard]] std::vector<uint8_t> GetData() const;

		private:
			Primitive();

		private:
			uint8_t m_Type = 0;
			std::vector<uint8_t>* m_Data = nullptr;
		};

		class Array : public Root
		{
		public:
			template<typename T>
			static Ref<Array> CreateArray(const std::string& name, Meta::Type type, std::vector<T> value)
			{
				Ref<Array> arr = Ref<Array>();
				arr->SetName(name);
				arr->m_Wrapper = static_cast<uint8_t>(Meta::Wrapper::ARRAY);
				arr->m_Type = static_cast<uint8_t>(type);
				arr->m_Count = static_cast<uint32_t>(value.size());
				arr->m_Data = new std::vector<uint8_t>(sizeof(T) * arr->m_Count);
				arr->m_Size += static_cast<uint32_t>(value.size() * sizeof(T));
				uint16_t iterator = 0;
				Code::template Encode<T>(*arr->m_Data, iterator, value);

				return arr;
			}

			static Ref<Array> CreateString(const std::string& name, Meta::Type type, std::string value)
			{
				Ref<Array>str = Ref<Array>();
				str->SetName(name);
				str->m_Wrapper = static_cast<uint8_t>(Meta::Wrapper::STRING);
				str->m_Type = static_cast<uint8_t>(type);
				str->m_Count = static_cast<uint32_t>(value.size());
				str->m_Data = new std::vector<uint8_t>(value.size());
				str->m_Size += static_cast<uint32_t>(value.size());
				uint16_t iterator = 0;
				Code::template Encode<std::string>(*str->m_Data, iterator, value);
			
				return str;
			}

			virtual void Pack(std::vector<uint8_t>& buffer, uint16_t& iterator) override;
			static Ref<Array> Unpack(const std::vector<uint8_t>& buffer, uint16_t& iterator);

		public:
			Array();

			// static Array UnpackA(const std::vector<uint8_t>& buffer, uint16_t& iterator);
			// static Array UnpackS(const std::vector<uint8_t>& buffer, uint16_t& iterator);

		private:
			uint8_t m_Type = 0;
			uint32_t m_Count = 0;
			std::vector<uint8_t>* m_Data = nullptr;
		};

		class Object : public Root
		{
		public:
			
		};
	};
}
