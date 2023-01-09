#pragma once

namespace Almond
{
	class Serializer
	{
	public:
		template<typename T>
		static void Serialize(const T& value, const std::string& filepath);

		template<typename T>
		static void Serialize(const std::vector<T>& value, const std::string& filepath);

		template<typename U, typename T>
		static void Serialize(const std::unordered_map<U, T>& value, const std::string& filepath);

		template<typename T>
		static void Deserialize(T& out, const std::string& filepath);

		template<typename T>
		static void Deserialize(std::vector<T>& out, const std::string& filepath);

		template<typename U, typename T>
		static bool Deserialize(std::unordered_map<U, T>& out, const std::filesystem::path& filepath);
	};
}
