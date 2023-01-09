#pragma once

#include <vector>

namespace Almond
{
	namespace ObjectModel
	{
		class Root;
	}

	namespace Code
	{
		namespace Utils
		{
			bool IsLittleEndian();
			void Save(const char* file, const std::vector<uint8_t>& buffer);
			std::vector<uint8_t> Load(const char* path);
			void RetrieveAndSave(ObjectModel::Root* r);
		}

		template<typename T>
		void Encode(std::vector<uint8_t>& buffer, uint16_t& iterator, T value)
		{
			for (unsigned i = 0; i < sizeof(T); i++)
			{
				buffer[(iterator)++] = (value >> (8 * (sizeof(T) - 1 - i))); // (((sizeof(T) * 8) - 8) - 8 * i)
			}
		}

		template<>
		inline void Encode<double>(std::vector<uint8_t>& buffer, uint16_t& iterator, double value)
		{
			const int64_t result = *reinterpret_cast<int64_t*>(&value); // NOLINT(clang-diagnostic-undefined-reinterpret-cast)
			Encode<int64_t>(buffer, iterator, result);
		}

		template<>
		inline void Encode<float>(std::vector<uint8_t>& buffer, uint16_t& iterator, float value)
		{
			const int32_t result = *reinterpret_cast<int32_t*>(&value); // NOLINT(clang-diagnostic-undefined-reinterpret-cast)
			Encode<int32_t>(buffer, iterator, result);
		}

		template<>
		inline void Encode<std::string>(std::vector<uint8_t>& buffer, uint16_t& iterator, std::string value)
		{
			for (const auto i : value)
			{
				Encode<uint8_t>(buffer, iterator, i);
			}
		}

		template<typename T>
		void Encode(std::vector<uint8_t>& buffer, uint16_t& iterator, std::vector<T> value)
		{
			for (unsigned i = 0; i < value.size(); i++)
			{
				Encode<T>(buffer, iterator, value[i]);
			}
		}


		template<typename T>
		T Decode(const std::vector<uint8_t>& buffer, uint16_t& it)
		{
			T result = 0;

			for (unsigned i = 0; i < sizeof(T); i++)
			{
				T temp = static_cast<T>(buffer[it++]) << (8 * (sizeof(T) - 1 - i));
				result |= temp;
			}
			
			return result;
		}

		template<>
		inline std::string Decode<std::string>(const std::vector<uint8_t>& buffer, uint16_t& it)
		{
			it -= 2;
			const auto size = Decode<int16_t>(buffer, it);

			std::string result((buffer.begin() + it), (buffer.begin() + (it + size)));
			it += size;

			return result;

		}


		template<typename ...>
		void Decode(const std::vector<uint8_t>& buffer, uint16_t& it, std::vector<uint8_t>& dest)
		{
			for (unsigned i = 0; i < dest.size(); i++)
			{
				dest[i] = buffer[it++];
			}
		}
	}
}
