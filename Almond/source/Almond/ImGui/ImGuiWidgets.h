#pragma once

<<<<<<< HEAD
#include "Almond/Editor/EditorResources.h"
=======
#include "Almond/Asset/Asset.h"
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
#include "Almond/Utils/StringUtils.h"

#include "choc/text/choc_StringUtilities.h"
#include "imgui/imgui.h"

template<typename T>
ImVec2 operator*(const ImVec2& v, T scalar);

namespace Almond
{
	namespace UI
	{
		static bool IsMatchingSearch(const std::string& item, std::string_view searchQuery, bool caseSensitive = false, bool stripWhiteSpaces = false, bool stripUnderscores = false)
		{
			if (searchQuery.empty()) return true;

			if (item.empty()) return false;

			std::string itemSanitized = stripUnderscores ? choc::text::replace(item, "_", " ") : item;

			if (stripWhiteSpaces)
			{
				itemSanitized = choc::text::replace(itemSanitized, " ", "");
			}

			std::string searchString = stripWhiteSpaces ? choc::text::replace(searchQuery, " ", "") : std::string(searchQuery);

			if (!caseSensitive)
			{
				itemSanitized = Utils::String::ToLower(itemSanitized);
				searchString = Utils::String::ToLower(searchString);
			}

			bool result = false;
			if (choc::text::contains(searchString, " "))
			{
				const std::vector<std::string> searchTerms = choc::text::splitAtWhitespace(searchString);
				for (const auto& searchTerm : searchTerms)
				{
					if (!searchTerm.empty() && choc::text::contains(itemSanitized, searchTerm))
					{
						result = true;
					}
					else
					{
						result = false;
						break;
					}
				}
			}
			else
			{
				result = choc::text::contains(itemSanitized, searchString);
			}

			return result;
		}

		class Widgets
		{
		public:
			template<uint32_t BuffSize = 256, typename StringType>
			static bool SearchWidget(StringType& searchString, const char* hint = "Search...", bool* grabFocus = nullptr);

			static bool AssetSearchPopup(const char* ID, AssetType assetType, AssetHandle& selected, bool* cleared = nullptr, const char* hint = "Search Assets", const ImVec2& size = ImVec2{ 250.0f, 350.0f });
			static bool AssetSearchPopup(const char* ID, AssetType assetType, AssetHandle& selected, bool allowMemoryOnlyAssets, bool* cleared = nullptr, const char* hint = "Search Assets", const ImVec2& size = ImVec2{ 250.0f, 350.0f });
			static bool AssetSearchPopup(const char* ID, AssetHandle& selected, bool* cleared = nullptr, const char* hint = "Search Assets", const ImVec2& size = ImVec2{ 250.0f, 350.0f }, std::initializer_list<AssetType> assetTypes = {});

			static bool OptionsButton();
		}; // Widgets
	}
}
