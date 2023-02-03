#include "alpch.h"
#include "ImGuiWidgets.h"

#include "Almond/Asset/AssetManager.h"
#include "ImGui.h"
#include "Almond/Editor/EditorResources.h"

template<typename T>
ImVec2 operator*(const ImVec2& v, T scalar)
{
	return { v.x * scalar, v.y * scalar };
}

namespace Almond::UI
{
	bool Widgets::AssetSearchPopup(const char* ID, AssetType assetType, AssetHandle& selected, bool* cleared, const char* hint, const ImVec2& size)
	{
		UI::ScopedColor popupBG(ImGuiCol_PopupBg, UI::ColorWithMultipliedValue(Colors::Theme::background, 1.6f));

		bool modified = false;

		std::string preview;

		const auto& assetRegistry = AssetManager::GetAssetRegistry();
		AssetHandle current = selected;

		ImGui::SetNextWindowSize({ size.x, 0.0f });

		static bool grabFocus = true;

		if (UI::BeginPopup(ID, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize))
		{
			static std::string searchString;

			if (ImGui::GetCurrentWindow()->Appearing)
			{
				grabFocus = true;
				searchString.clear();
			}

			// Search widget
			UI::ShiftCursor(3.0f, 2.0f);
			ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - ImGui::GetCursorPosX() * 2.0f);
			SearchWidget(searchString, hint, &grabFocus);

			const bool searching = !searchString.empty();

			// Clear property button
			if (cleared != nullptr)
			{
				UI::ScopedColorStack buttonColors(
					ImGuiCol_Button, UI::ColorWithMultipliedValue(Colors::Theme::background, 1.0f),
					ImGuiCol_ButtonHovered, UI::ColorWithMultipliedValue(Colors::Theme::background, 1.2f),
					ImGuiCol_ButtonActive, UI::ColorWithMultipliedValue(Colors::Theme::background, 0.9f));

				UI::ScopedStyle border(ImGuiStyleVar_FrameBorderSize, 0.0f);

				ImGui::SetCursorPosX(0);

				ImGui::PushItemFlag(ImGuiItemFlags_NoNav, searching);

				if (ImGui::Button("CLEAR", { ImGui::GetWindowWidth(), 0.0f }))
				{
					*cleared = true;
					modified = true;
				}

				ImGui::PopItemFlag();
			}

			// List of assets
			{
				UI::ScopedColor listBoxBg(ImGuiCol_FrameBg, IM_COL32_DISABLE);
				UI::ScopedColor listBoxBorder(ImGuiCol_Border, IM_COL32_DISABLE);

				const ImGuiID listID = ImGui::GetID("##SearchListBox");
				//if (ImGui::BeginChild(listID, ImVec2(-FLT_MIN, itemHeight * 10.0f), false))
				if (ImGui::BeginListBox("##SearchListBox", ImVec2(-FLT_MIN, 0.0f)))
				{
					bool forwardFocus = false;

					const ImGuiContext& g = *GImGui;
					if (g.NavJustMovedToId != 0)
					{
						if (g.NavJustMovedToId == listID)
						{
							forwardFocus = true;
							// ActivateItem moves keyboard navigation focuse inside of the window
							ImGui::ActivateItem(listID);
							ImGui::SetKeyboardFocusHere(1);
						}
					}

					for (const auto& metadata : assetRegistry | std::views::values)
					{
						if (metadata.Type != assetType) continue;

						const std::string assetName = metadata.FilePath.stem().string();

						if (!searchString.empty() && !UI::IsMatchingSearch(assetName, searchString)) continue;

						const bool is_selected = (current == metadata.Handle);
						if (ImGui::Selectable(assetName.c_str(), is_selected))
						{
							current = metadata.Handle;
							selected = metadata.Handle;
							modified = true;
						}

						if (forwardFocus)
						{
							forwardFocus = false;
						}
						else if (is_selected)
						{
							ImGui::SetItemDefaultFocus();
						}
					}

					ImGui::EndListBox();
				}
			}
			if (modified)
			{
				ImGui::CloseCurrentPopup();
			}

			UI::EndPopup();
		}

		return modified;
	}

	bool Widgets::AssetSearchPopup(const char* ID, AssetType assetType, AssetHandle& selected, bool allowMemoryOnlyAssets, bool* cleared, const char* hint /*= "Search Assets"*/, const ImVec2& size)
	{
		UI::ScopedColor popupBG(ImGuiCol_PopupBg, UI::ColorWithMultipliedValue(Colors::Theme::background, 1.6f));

		bool modified = false;

		std::string preview;

		const auto& assetRegistry = AssetManager::GetAssetRegistry();
		AssetHandle current = selected;

		ImGui::SetNextWindowSize({ size.x, 0.0f });

		static bool grabFocus = true;

		if (UI::BeginPopup(ID, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize))
		{
			static std::string searchString;

			if (ImGui::GetCurrentWindow()->Appearing)
			{
				grabFocus = true;
				searchString.clear();
			}

			// Search widget
			UI::ShiftCursor(3.0f, 2.0f);
			ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - ImGui::GetCursorPosX() * 2.0f);
			SearchWidget(searchString, hint, &grabFocus);

			const bool searching = !searchString.empty();

			// Clear property button
			if (cleared != nullptr)
			{
				UI::ScopedColorStack buttonColors(
					ImGuiCol_Button, UI::ColorWithMultipliedValue(Colors::Theme::background, 1.0f),
					ImGuiCol_ButtonHovered, UI::ColorWithMultipliedValue(Colors::Theme::background, 1.2f),
					ImGuiCol_ButtonActive, UI::ColorWithMultipliedValue(Colors::Theme::background, 0.9f));

				UI::ScopedStyle border(ImGuiStyleVar_FrameBorderSize, 0.0f);

				ImGui::SetCursorPosX(0);

				ImGui::PushItemFlag(ImGuiItemFlags_NoNav, searching);

				if (ImGui::Button("CLEAR", { ImGui::GetWindowWidth(), 0.0f }))
				{
					*cleared = true;
					modified = true;
				}

				ImGui::PopItemFlag();
			}

			// List of assets
			{
				UI::ScopedColor listBoxBg(ImGuiCol_FrameBg, IM_COL32_DISABLE);
				UI::ScopedColor listBoxBorder(ImGuiCol_Border, IM_COL32_DISABLE);

				const ImGuiID listID = ImGui::GetID("##SearchListBox");
				//if (ImGui::BeginChild(listID, ImVec2(-FLT_MIN, itemHeight * 10.0f), false))
				if (ImGui::BeginListBox("##SearchListBox", ImVec2(-FLT_MIN, 0.0f)))
				{
					bool forwardFocus = false;

					const ImGuiContext& g = *GImGui;
					if (g.NavJustMovedToId != 0)
					{
						if (g.NavJustMovedToId == listID)
						{
							forwardFocus = true;
							// ActivateItem moves keyboard navigation focus inside of the window
							ImGui::ActivateItem(listID);
							ImGui::SetKeyboardFocusHere(1);
						}
					}

					for (const auto& metadata : assetRegistry | std::views::values)
					{
						if (allowMemoryOnlyAssets != metadata.IsMemoryAsset) continue;

						if (metadata.Type != assetType) continue;

						const std::string assetName = metadata.IsMemoryAsset ? metadata.FilePath.string() : metadata.FilePath.stem().string();

						if (!searchString.empty() && !UI::IsMatchingSearch(assetName, searchString)) continue;

						const bool is_selected = (current == metadata.Handle);
						if (ImGui::Selectable(assetName.c_str(), is_selected))
						{
							current = metadata.Handle;
							selected = metadata.Handle;
							modified = true;
						}

						if (forwardFocus)
						{
							forwardFocus = false;
						}
						else if (is_selected)
						{
							ImGui::SetItemDefaultFocus();
						}
					}

					//ImGui::EndChild();
					ImGui::EndListBox();
				}
			}
			if (modified)
			{
				ImGui::CloseCurrentPopup();
			}

			UI::EndPopup();
		}

		return modified;
	}

	bool Widgets::AssetSearchPopup(const char* ID, AssetHandle& selected, bool* cleared, const char* hint, const ImVec2& size, std::initializer_list<AssetType> assetTypes)
	{
		UI::ScopedColor popupBG(ImGuiCol_PopupBg, UI::ColorWithMultipliedValue(Colors::Theme::background, 1.6f));

		bool modified = false;

		std::string preview;

		const auto& assetRegistry = AssetManager::GetAssetRegistry();
		AssetHandle current = selected;

		ImGui::SetNextWindowSize({ size.x, 0.0f });

		static bool grabFocus = true;

		if (UI::BeginPopup(ID, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize))
		{
			static std::string searchString;

			if (ImGui::GetCurrentWindow()->Appearing)
			{
				grabFocus = true;
				searchString.clear();
			}

			// Search widget
			UI::ShiftCursor(3.0f, 2.0f);
			ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - ImGui::GetCursorPosX() * 2.0f);
			SearchWidget(searchString, hint, &grabFocus);

			const bool searching = !searchString.empty();

			// Clear property button
			if (cleared != nullptr)
			{
				UI::ScopedColorStack buttonColors(
					ImGuiCol_Button, UI::ColorWithMultipliedValue(Colors::Theme::background, 1.0f),
					ImGuiCol_ButtonHovered, UI::ColorWithMultipliedValue(Colors::Theme::background, 1.2f),
					ImGuiCol_ButtonActive, UI::ColorWithMultipliedValue(Colors::Theme::background, 0.9f));

				UI::ScopedStyle border(ImGuiStyleVar_FrameBorderSize, 0.0f);

				ImGui::SetCursorPosX(0);

				ImGui::PushItemFlag(ImGuiItemFlags_NoNav, searching);

				if (ImGui::Button("CLEAR", { ImGui::GetWindowWidth(), 0.0f }))
				{
					*cleared = true;
					modified = true;
				}

				ImGui::PopItemFlag();
			}

			// List of assets
			{
				UI::ScopedColor listBoxBg(ImGuiCol_FrameBg, IM_COL32_DISABLE);
				UI::ScopedColor listBoxBorder(ImGuiCol_Border, IM_COL32_DISABLE);

				const ImGuiID listID = ImGui::GetID("##SearchListBox");
				//if (ImGui::BeginChild(listID, ImVec2(-FLT_MIN, itemHeight * 10.0f), false))
				if (ImGui::BeginListBox("##SearchListBox", ImVec2(-FLT_MIN, 0.0f)))
				{
					bool forwardFocus = false;

					const ImGuiContext& g = *GImGui;
					if (g.NavJustMovedToId != 0)
					{
						if (g.NavJustMovedToId == listID)
						{
							forwardFocus = true;
							// ActivateItem moves keyboard navigation focus inside of the window
							ImGui::ActivateItem(listID);
							ImGui::SetKeyboardFocusHere(1);
						}
					}

					for (const auto& metadata : assetRegistry | std::views::values)
					{
						bool isValidType = false;

						for (const AssetType type : assetTypes)
						{
							if (metadata.Type == type)
							{
								isValidType = true;
								break;
							}
						}

						if (!isValidType) continue;

						const std::string assetName = metadata.FilePath.stem().string();

						if (!searchString.empty() && !UI::IsMatchingSearch(assetName, searchString)) continue;

						std::string label = fmt::format("{}##{}", assetName, metadata.FilePath.string());

						const bool is_selected = (current == metadata.Handle);
						if (ImGui::Selectable(label.c_str(), is_selected))
						{
							current = metadata.Handle;
							selected = metadata.Handle;
							modified = true;
						}

						{
							const std::string& assetType = Utils::ToUpper(Utils::AssetTypeToString(metadata.Type));
							const ImVec2 textSize = ImGui::CalcTextSize(assetType.c_str());
							const ImVec2 rectSize = ImGui::GetItemRectSize();
							const float paddingX = ImGui::GetStyle().FramePadding.x;

							ImGui::SameLine(rectSize.x - textSize.x - paddingX);

							UI::ScopedColor textColor(ImGuiCol_Text, Colors::Theme::textDarker);
							ImGui::TextUnformatted(assetType.c_str());
						}

						if (forwardFocus)
						{
							forwardFocus = false;
						}
						else if (is_selected)
						{
							ImGui::SetItemDefaultFocus();
						}
					}

					//ImGui::EndChild();
					ImGui::EndListBox();
				}
			}
			if (modified)
			{
				ImGui::CloseCurrentPopup();
			}

			UI::EndPopup();
		}

		return modified;
	}

	bool Widgets::OptionsButton()
	{
		{
			const bool clicked = ImGui::InvisibleButton("##options", ImVec2{ ImGui::GetFrameHeight(), ImGui::GetFrameHeight() });

			const float spaceAvail = std::min(ImGui::GetItemRectSize().x, ImGui::GetItemRectSize().y);
			constexpr float desiredIconSize = 15.0f;
			const float padding = std::max((spaceAvail - desiredIconSize) / 2.0f, 0.0f);

			constexpr auto buttonColor = Colors::Theme::text;
<<<<<<< HEAD
			const auto value = static_cast<uint8_t>(ImColor(buttonColor).Value.x * 255);
=======
			const uint8_t value = static_cast<uint8_t>(ImColor(buttonColor).Value.x * 255);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			UI::DrawButtonImage(EditorResources::GearIcon, IM_COL32(value, value, value, 200),
				IM_COL32(value, value, value, 255),
				IM_COL32(value, value, value, 150),
				UI::RectExpanded(UI::GetItemRect(), -padding, -padding));
			return clicked;
		}
	}
<<<<<<< HEAD
=======

	template <uint32_t BuffSize, typename StringType>
	bool Widgets::SearchWidget(StringType& searchString, const char* hint, bool* grabFocus)
	{
		PushID();

		ShiftCursorY(1.0f);

		const bool layoutSuspended = []
		{
			const ImGuiWindow* window = ImGui::GetCurrentWindow();
			if (window->DC.CurrentLayout)
			{
				ImGui::SuspendLayout();
				return true;
			}
			return false;
		}();

		bool modified = false;
		bool searching;

		const float areaPosX = ImGui::GetCursorPosX();
		const float framePaddingY = ImGui::GetStyle().FramePadding.y;

		UI::ScopedStyle rounding(ImGuiStyleVar_FrameRounding, 3.0f);
		UI::ScopedStyle padding(ImGuiStyleVar_FramePadding, ImVec2(28.0f, framePaddingY));

		if constexpr (std::is_same_v<StringType, std::string>)
		{
			char searchBuffer[BuffSize]{};
			strcpy_s<BuffSize>(searchBuffer, searchString.c_str());
			if (ImGui::InputText(GenerateID(), searchBuffer, BuffSize))
			{
				searchString = searchBuffer;
				modified = true;
			}
			else if (ImGui::IsItemDeactivatedAfterEdit())
			{
				searchString = searchBuffer;
				modified = true;
			}

			searching = searchBuffer[0] != 0;
		}
		else
		{
			static_assert(std::is_same_v<decltype(&searchString[0]), char*>,
				"searchString parameter must be std::string& or char*");

			if (ImGui::InputText(GenerateID(), searchString, BuffSize))
			{
				modified = true;
			}
			else if (ImGui::IsItemDeactivatedAfterEdit())
			{
				modified = true;
			}

			searching = searchString[0] != 0;
		}

		if (grabFocus && *grabFocus)
		{
			if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)
				&& !ImGui::IsAnyItemActive()
				&& !ImGui::IsMouseClicked(0))
			{
				ImGui::SetKeyboardFocusHere(-1);
			}

			if (ImGui::IsItemFocused())
			{
				*grabFocus = false;
			}
		}

		DrawItemActivityOutline(3.0f, true, Colors::Theme::accent);
		ImGui::SetItemAllowOverlap();

		ImGui::SameLine(areaPosX + 5.0f);

		if (layoutSuspended)
		{
			ImGui::ResumeLayout();
		}

		ImGui::BeginHorizontal(GenerateID(), ImGui::GetItemRectSize());

		// Search icon
		{
			const ImVec2 iconSize(ImGui::GetTextLineHeight(), ImGui::GetTextLineHeight());
			const float iconYOffset = framePaddingY - 3.0f;
			UI::ShiftCursorY(iconYOffset);
			UI::Image(EditorResources::SearchIcon, iconSize, ImVec2(0, 0), ImVec2(1, 1), ImVec4(1.0f, 1.0f, 1.0f, 0.2f));
			UI::ShiftCursorY(-iconYOffset);

			// Hint
			if (!searching)
			{
				UI::ShiftCursorY(-framePaddingY + 1.0f);
				UI::ScopedColor text(ImGuiCol_Text, Colors::Theme::textDarker);
				UI::ScopedStyle padding(ImGuiStyleVar_FramePadding, ImVec2(0.0f, framePaddingY));
				ImGui::TextUnformatted(hint);
				UI::ShiftCursorY(-1.0f);
			}
		}

		ImGui::Spring();

		// Clear icon
		if (searching)
		{
			constexpr float spacingX = 4.0f;
			const float lineHeight = ImGui::GetItemRectSize().y - framePaddingY / 2.0f;

			if (ImGui::InvisibleButton(GenerateID(), ImVec2{ lineHeight, lineHeight }))
			{
				if constexpr (std::is_same_v<StringType, std::string>)
				{
					searchString.clear();
				}
				else
				{
					memset(searchString, 0, BuffSize);
				}

				modified = true;
			}

			if (ImGui::IsMouseHoveringRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax()))
			{
				ImGui::SetMouseCursor(ImGuiMouseCursor_Arrow);
			}

			UI::DrawButtonImage(EditorResources::ClearIcon, IM_COL32(160, 160, 160, 200),
				IM_COL32(170, 170, 170, 255),
				IM_COL32(160, 160, 160, 150),
				UI::RectExpanded(UI::GetItemRect(), -2.0f, -2.0f));

			ImGui::Spring(-1.0f, spacingX * 2.0f);
		}

		ImGui::EndHorizontal();
		UI::ShiftCursorY(-1.0f);
		UI::PopID();
		return modified;
	}
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
}
