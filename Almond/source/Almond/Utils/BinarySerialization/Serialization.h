#pragma once

#include <string>
#include <vector>

#define abstract

namespace Almond
{
	namespace Core
	{
		template<typename T>
		void Encode(std::vector<int8_t>* buffer, uint16_t* iterator, T value);

		template <>
		void Encode<double>(std::vector<int8_t>* buffer, uint16_t* iterator, double value);

		template <>
		void Encode<float>(std::vector<int8_t>* buffer, uint16_t* iterator, float value);

		template <>
		void Encode<std::string>(std::vector<int8_t>* buffer, uint16_t* iterator, std::string value);

		template<typename T>
		void Encode(std::vector<int8_t>* buffer, uint16_t* iterator, std::vector<T> value);
	}

	namespace ObjectModel
	{
		enum class Wrapper : uint8_t
		{
			PRIMITIVE = 1,
			ARRAY,
			STRING,
			OBJECT
		};

		enum class Type : uint8_t
		{
			I8 = 1, I16, I32, I64,
			U8, U16, U32, U64,
			FLOAT, DOUBLE,
			BOOl
		};

		abstract class Root
		{
		public:
			[[nodiscard]] uint32_t GetSize() const { return Size; }

			void SetName(const std::string& name);
			std::string GetName() { return Name; }

			virtual void Pack(std::vector<int8_t>* buffer, uint16_t* iterator)
			{
				// maybe pure virtual
			}

		protected:
			Root();

		protected:
			std::string Name;
			uint16_t NameLength;
			uint8_t Wrapper;
			uint32_t Size;
		};

		class Primitive : public Root
		{
		public:
			template<typename T>
			static Primitive* Create(const std::string& name, Type type, T value)
			{
				const auto p = new Primitive();
				p->SetName(name);
				p->Wrapper = static_cast<uint8_t>(Wrapper::PRIMITIVE);
				p->Type = static_cast<uint8_t>(type);
				p->Data = new std::vector<int8_t>(sizeof(value));
				p->Size += p->Data->size();
				uint16_t iterator = 0;

				Core::template Encode<T>(p->Data, &iterator, value);

				return p;
			}

			virtual void Pack(std::vector<int8_t>* buffer, uint16_t* iterator) override;

		private:
			Primitive();

		private:
			uint8_t Type = 0;
			std::vector<int8_t>* Data = nullptr;

		};

		class Array : public Root
		{
		public:
			template<typename T>
			static Array* CreateArray(const std::string& name, Type type, std::vector<T> value)
			{
				const auto arr = new Array();
				arr->SetName(name);
				arr->Wrapper = static_cast<uint8_t>(Wrapper::ARRAY);
				arr->Type = static_cast<uint8_t>(type);
				arr->Count = value.size();
				arr->Data = new std::vector<int8_t>(value.size() * sizeof(T));
				arr->Size += value.size() * sizeof(T);
				uint16_t iterator = 0;

				Core::template Encode<T>(arr->Data, &iterator, value);

				return arr;
			}

			static Array* CreateString(const std::string& name, Type type, std::string value)
			{
				const auto str = new Array();
				str->SetName(name);
				str->Wrapper = static_cast<uint8_t>(Wrapper::STRING);
				str->Type = static_cast<uint8_t>(type);
				str->Count = value.size();
				str->Data = new std::vector<int8_t>(value.size());
				str->Size += value.size();
				uint16_t iterator = 0;

				Core::template Encode<std::string>(str->Data, &iterator, value);

				return str;
			}

			virtual void Pack(std::vector<int8_t>* buffer, uint16_t* iterator) override;

		private:
			Array();

		private:
			uint8_t Type = 0;
			uint32_t Count = 0;
			std::vector<int8_t>* Data = nullptr;
		};

		class Object : public Root
		{
		public:
			Object(const std::string& name);

			Root* FindByName(const std::string& name);
			void AddEntity(Root* entity);

			virtual void Pack(std::vector<int8_t>* buffer, uint16_t* iterator) override;

		private:
			// Replace to map
			std::vector<Root*> Entities;
			uint16_t Count = 0;
		};
	}

	namespace Core
	{
		namespace Utils
		{
			bool IsLittleEndian();

			void Save(const char* file, const std::vector<int8_t>& buffer);

			void RetrieveAndSave(ObjectModel::Root* root);
		}

		template<typename T>
		void Encode(std::vector<int8_t>* buffer, uint16_t* iterator, T value)
		{
			for (unsigned i = 0; i < sizeof(T); i++)
			{
				(*buffer)[(*iterator)++] = (value >> (8 * (sizeof(T) - 1 - i))); // (((sizeof(T) * 8) - 8) - 8 * i)
			}
		}

		template <>
		inline void Encode<double>(std::vector<int8_t>* buffer, uint16_t* iterator, double value)
		{
			const int64_t result = *reinterpret_cast<int64_t*>(&value);  // NOLINT(clang-diagnostic-undefined-reinterpret-cast)
			Encode<int64_t>(buffer, iterator, result);
		}

		template <>
		inline void Encode<float>(std::vector<int8_t>* buffer, uint16_t* iterator, float value)
		{
			const int32_t result = *reinterpret_cast<int32_t*>(&value);  // NOLINT(clang-diagnostic-undefined-reinterpret-cast)
			Encode<int32_t>(buffer, iterator, result);
		}

		template <>
		inline void Encode<std::string>(std::vector<int8_t>* buffer, uint16_t* iterator, std::string value)
		{
			for (const char i : value)
			{
				Encode<char>(buffer, iterator, i);
			}
		}

		template<typename T>
		void Encode(std::vector<int8_t>* buffer, uint16_t* iterator, std::vector<T> value)
		{
			for (unsigned i = 0; i < value.size(); i++)
			{
				Encode<T>(buffer, iterator, value[i]);
			}
		}
	}
}