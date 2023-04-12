#include "alpch.h"
#include "Code.h"

#include "ObjectModel.h"

#include <bitset>
#include <fstream>

namespace Almond
{
	namespace Code
	{
		bool Utils::IsLittleEndian()
		{
			constexpr uint8_t a = 5;
			const std::string result = std::bitset<8>(a).to_string();
			return (result.back() == '1') ? true : false;
		}

		void Utils::Save(const char* file, const std::vector<uint8_t>& buffer)
		{
			std::ofstream out;
			out.open(file);

			for (const auto i : buffer)
			{
				out << i;
			}

			out.close();
		}

		std::vector<uint8_t> Utils::Load(const char* path)
		{
			std::ifstream in(path, std::ios::binary);
			std::vector<uint8_t> result((std::istreambuf_iterator(in)), (std::istreambuf_iterator<char>()));
			return result;
		}

		void Utils::RetrieveAndSave(ObjectModel::Root* r)
		{
			uint16_t iterator = 0;
			std::vector<uint8_t> buffer(r->GetSize());
			const std::string name = r->GetName().substr(0, r->GetName().length()).append(".hex");
			r->Pack(buffer, iterator);
			Save(name.c_str(), buffer);
		}
	}
}
