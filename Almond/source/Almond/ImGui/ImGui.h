#pragma once

#include "Almond/Asset/AssetMetadata.h"

#include <imgui/imgui.h>
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "imgui_internal.h"

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <filesystem>
#include <ranges>

#include "Almond/Scene/Entity.h"
#include "Almond/Asset/AssetManager.h"
<<<<<<< HEAD
#include "Almond/Editor/EditorResources.h"
=======
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
#include "Almond/Renderer/Texture.h"
#include "Almond/ImGui/Colors.h"
#include "Almond/ImGui/ImGuiUtilities.h"
#include "Almond/ImGui/ImGuiWidgets.h"
#include "Almond/ImGui/ImGuiFonts.h"
#include "Almond/Utils/StringUtils.h"

<<<<<<< HEAD
#include "choc/text/choc_StringUtilities.h"

=======
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
namespace Almond
{
	namespace UI
	{

		#define AL_MESSAGE_BOX_OK_BUTTON		BIT(0)
		#define AL_MESSAGE_BOX_CANCEL_BUTTON	BIT(1)
		#define AL_MESSAGE_BOX_USER_FUNC		BIT(2)

		static int s_UIContextID = 0;
		static uint32_t s_Counter = 0;
		static char s_IDBuffer[16] = "##";
		static char s_LabelIDBuffer[1024];
		static char* s_MultilineBuffer = nullptr;

		struct MessageBoxData
		{
			std::string Title;
			std::string Body;
			uint32_t Flags = 0;
			uint32_t Width = 0;
			uint32_t Height = 0;
			std::function<void()> UserRenderFunction;

			bool ShouldOpen = true;
		};
		static std::unordered_map<std::string, MessageBoxData> s_MessageBoxes;

		void Image(const Ref<Image2D>& image, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), const ImVec4& tint_col = ImVec4(1, 1, 1, 1), const ImVec4& border_col = ImVec4(0, 0, 0, 0));
		void Image(const Ref<Image2D>& image, uint32_t layer, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), const ImVec4& tint_col = ImVec4(1, 1, 1, 1), const ImVec4& border_col = ImVec4(0, 0, 0, 0));
		void ImageMip(const Ref<Image2D>& image, uint32_t mip, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), const ImVec4& tint_col = ImVec4(1, 1, 1, 1), const ImVec4& border_col = ImVec4(0, 0, 0, 0));
		void Image(const Ref<Texture2D>& texture, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), const ImVec4& tint_col = ImVec4(1, 1, 1, 1), const ImVec4& border_col = ImVec4(0, 0, 0, 0));
		bool ImageButton(const Ref<Image2D>& image, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), int frame_padding = -1, const ImVec4& bg_col = ImVec4(0, 0, 0, 0), const ImVec4& tint_col = ImVec4(1, 1, 1, 1));
		bool ImageButton(const char* stringID, const Ref<Image2D>& image, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), int frame_padding = -1, const ImVec4& bg_col = ImVec4(0, 0, 0, 0), const ImVec4& tint_col = ImVec4(1, 1, 1, 1));
		bool ImageButton(const Ref<Texture2D>& texture, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), int frame_padding = -1, const ImVec4& bg_col = ImVec4(0, 0, 0, 0), const ImVec4& tint_col = ImVec4(1, 1, 1, 1));
		bool ImageButton(const char* stringID, const Ref<Texture2D>& texture, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), int frame_padding = -1, const ImVec4& bg_col = ImVec4(0, 0, 0, 0), const ImVec4& tint_col = ImVec4(1, 1, 1, 1));

		static const char* GenerateID()
		{
			itoa(s_Counter++, s_IDBuffer + 2, 16);
			return s_IDBuffer;
		}

		static const char* GenerateLabelID(std::string_view label)
		{
			*fmt::format_to_n(s_LabelIDBuffer, std::size(s_LabelIDBuffer), "{}##{}", label, s_Counter++).out = 0;
			return s_LabelIDBuffer;
		}

		static ImFont* FindFont(const std::string& fontName)
		{
			return Fonts::Get(fontName);
		}

		static void HelpMarker(const char* desc)
		{
			ImGui::TextDisabled("(?)");
			if (ImGui::IsItemHovered())
			{
				ImGui::BeginTooltip();
				ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
				ImGui::TextUnformatted(desc);
				ImGui::PopTextWrapPos();
				ImGui::EndTooltip();
			}
		}

		static bool IsInputEnabled()
		{
			const auto& io = ImGui::GetIO();
			return (io.ConfigFlags & ImGuiConfigFlags_NoMouse) == 0 && (io.ConfigFlags & ImGuiConfigFlags_NavNoCaptureKeyboard) == 0;
		}

		static void SetInputEnabled(bool enable)
		{
			auto& io = ImGui::GetIO();

			if (enable)
			{
				io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
				io.ConfigFlags &= ~ImGuiConfigFlags_NavNoCaptureKeyboard;
			}
			else
			{
				io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
				io.ConfigFlags |= ImGuiConfigFlags_NavNoCaptureKeyboard;
			}
		}

		static void PushID()
		{
			ImGui::PushID(s_UIContextID++);
			s_Counter = 0;
		}

		static void PopID()
		{
			ImGui::PopID();
			s_UIContextID--;
		}

		static void PushFontBold()
		{
			ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[0]);
		}

		static void PushFontLarge()
		{
			ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[1]);
		}

<<<<<<< HEAD
		template <uint32_t BuffSize, typename StringType>
		bool Almond::UI::Widgets::SearchWidget(StringType& searchString, const char* hint, bool* grabFocus)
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

=======
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
		template<uint32_t flags = 0, typename... TArgs>
		static void ShowSimpleMessageBox(const char* title, const char* content, TArgs&&... contentArgs)
		{
			auto& messageBoxData = s_MessageBoxes[title];
			messageBoxData.Title = fmt::format("{0}-MessageBox{1}", title, s_MessageBoxes.size() + 1);
			if constexpr (sizeof...(contentArgs) > 0)
			{
				messageBoxData.Body = fmt::format(content, std::forward<TArgs>(contentArgs)...);
			}
			else
			{
				messageBoxData.Body = content;
			}
			messageBoxData.Flags = flags;
			messageBoxData.Width = 600;
			messageBoxData.Height = 0;
			messageBoxData.ShouldOpen = true;
		}

		static void ShowMessageBox(const char* title, const std::function<void()>& renderFunction, uint32_t width = 600, uint32_t height = 0)
		{
			auto& messageBoxData = s_MessageBoxes[title];
			messageBoxData.Title = fmt::format("{0}##MessageBox{1}", title, s_MessageBoxes.size() + 1);
			messageBoxData.UserRenderFunction = renderFunction;
			messageBoxData.Flags = AL_MESSAGE_BOX_USER_FUNC;
			messageBoxData.Width = width;
			messageBoxData.Height = height;
			messageBoxData.ShouldOpen = true;
		}

		static void RenderMessageBoxes()
		{
			for (auto& messageBoxData : s_MessageBoxes | std::views::values)
			{
				if (messageBoxData.ShouldOpen)
				{
					ImGui::OpenPopup(messageBoxData.Title.c_str());
					messageBoxData.ShouldOpen = false;
				}

				ImVec2 center = ImGui::GetMainViewport()->GetCenter();
				ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
				ImGui::SetNextWindowSize(ImVec2{ static_cast<float>(messageBoxData.Width), static_cast<float>(messageBoxData.Height) });

				if (ImGui::BeginPopupModal(messageBoxData.Title.c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize))
				{
					if (messageBoxData.Flags & AL_MESSAGE_BOX_USER_FUNC)
					{
						AL_CORE_VERIFY(messageBoxData.UserRenderFunction, "No render function provided for message box!");
						messageBoxData.UserRenderFunction();
					}
					else
					{
						ImGui::TextWrapped(messageBoxData.Body.c_str());

						if (messageBoxData.Flags & AL_MESSAGE_BOX_OK_BUTTON)
						{
							if (ImGui::Button("Ok"))
							{
								ImGui::CloseCurrentPopup();
							}

							if (messageBoxData.Flags & AL_MESSAGE_BOX_CANCEL_BUTTON)
							{
								ImGui::SameLine();
							}
						}

						if (messageBoxData.Flags & AL_MESSAGE_BOX_CANCEL_BUTTON && ImGui::Button("Cancel"))
						{
							ImGui::CloseCurrentPopup();
						}
					}

					ImGui::EndPopup();
				}
			}
		}

		static void BeginPropertyGrid(uint32_t columns = 2)
		{
			PushID();
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 4.0f));
			ImGui::Columns(static_cast<int>(columns));
		}

		// Requires ImGui::TreePop() or UI::EndTreeNode()
		static bool PropertyGridHeader(const std::string& name, bool openByDefault = true)
		{
			ImGuiTreeNodeFlags treeNodeFlags = ImGuiTreeNodeFlags_Framed
				| ImGuiTreeNodeFlags_SpanAvailWidth
				| ImGuiTreeNodeFlags_AllowItemOverlap
				| ImGuiTreeNodeFlags_FramePadding;

			if (openByDefault)
			{
				treeNodeFlags |= ImGuiTreeNodeFlags_DefaultOpen;
			}

			bool open = false;
			constexpr float framePaddingX = 6.0f;
			constexpr float framePaddingY = 6.0f; // affects height of the header

			UI::ScopedStyle headerRounding(ImGuiStyleVar_FrameRounding, 0.0f);
			UI::ScopedStyle headerPaddingAndHeight(ImGuiStyleVar_FramePadding, ImVec2{ framePaddingX, framePaddingY });

			//UI::PushID();
			ImGui::PushID(name.c_str());
			open = ImGui::TreeNodeEx("##dummy_id", treeNodeFlags, Utils::ToUpper(name).c_str());
			//UI::PopID();
			ImGui::PopID();

			return open;
		}

		static bool TreeNodeWithIcon(const std::string& label, const Ref<Texture2D>& icon, const ImVec2& size, bool openByDefault = true)
		{
			ImGuiTreeNodeFlags treeNodeFlags = ImGuiTreeNodeFlags_Framed
				| ImGuiTreeNodeFlags_SpanAvailWidth
				| ImGuiTreeNodeFlags_AllowItemOverlap
				| ImGuiTreeNodeFlags_FramePadding;

			if (openByDefault)
			{
				treeNodeFlags |= ImGuiTreeNodeFlags_DefaultOpen;
			}

			bool open = false;
			constexpr float framePaddingX = 6.0f;
			constexpr float framePaddingY = 6.0f; // affects height of the header

			UI::ScopedStyle headerRounding(ImGuiStyleVar_FrameRounding, 0.0f);
			UI::ScopedStyle headerPaddingAndHeight(ImGuiStyleVar_FramePadding, ImVec2{ framePaddingX, framePaddingY });

			ImGui::PushID(label.c_str());
			open = ImGui::TreeNodeEx("##dummy_id", treeNodeFlags, "");

			const float lineHeight = ImGui::GetItemRectMax().y - ImGui::GetItemRectMin().y;
			ImGui::SameLine();
			UI::ShiftCursorY(size.y / 4.0f);
			UI::Image(icon, size);
			UI::ShiftCursorY(-(size.y / 4.0f));
			ImGui::SameLine();
			const float labelPos = -(lineHeight / 4.0f) + (ImGui::GetStyle().FramePadding.y / 2.0f);
			UI::ShiftCursorY(labelPos);
			ImGui::TextUnformatted(Utils::ToUpper(label).c_str());
			//UI::ShiftCursorY(-labelPos);

			ImGui::PopID();

			return open;
		}

		static void Separator()
		{
			ImGui::Separator();
		}

		static void BeginDisabled(bool disabled = true)
		{
			if (disabled)
			{
				ImGui::BeginDisabled(true);
			}
		}

		static bool IsItemDisabled()
		{
			return ImGui::GetItemFlags() & ImGuiItemFlags_Disabled;
		}

		static void EndDisabled()
		{
			// NOTE(Peter): Cheeky hack to prevent ImGui from asserting (required due to the nature of UI::BeginDisabled)
			if (GImGui->DisabledStackSize > 0)
			{
				ImGui::EndDisabled();
			}
		}

		// TODO: incomplete!!!
		static bool PropertyPath(const char* label, std::filesystem::path& value)
		{
			bool modified = false;

			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			char buffer[256];
			strcpy_s(buffer, value.string().c_str());

			if (ImGui::InputText(GenerateID(), buffer, 256, ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue))
			{
				value = buffer;
				modified = true;
			}

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::NextColumn();
<<<<<<< HEAD
			ImGui::Button(fmt::format("##{}", label).c_str(), { 10.0f, 5.0f }); // TODO: set button size!
=======
			ImGui::Button(std::string("##{}", label).c_str(), { 10.0f, 5.0f }); // TODO: set button size!
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, std::string& value)
		{
			bool modified = false;

			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			char buffer[256];
			strcpy_s(buffer, value.c_str());

			if (ImGui::InputText(GenerateID(), buffer, 256))
			{
				value = buffer;
				modified = true;
			}

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertyMultiline(const char* label, std::string& value)
		{
			bool modified = false;

			ImGui::Text(label);
			ImGui::NextColumn();
			ImGui::PushItemWidth(-1);

			if (!s_MultilineBuffer)
			{
				s_MultilineBuffer = hnew char[1024 * 1024]; // 1KB
				memset(s_MultilineBuffer, 0, 1024 * 1024);
			}

			strcpy_s(s_MultilineBuffer, sizeof(s_MultilineBuffer), value.c_str());

			if (ImGui::InputTextMultiline(GenerateID(), s_MultilineBuffer, 1024 * 1024))
			{
				value = s_MultilineBuffer;
				modified = true;
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();

			return modified;
		}

		static void Property(const char* label, const std::string& value)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);
			BeginDisabled();
			ImGui::InputText(GenerateID(), const_cast<char*>(value.c_str()), value.size(), ImGuiInputTextFlags_ReadOnly);
			EndDisabled();

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();
		}

		static void Property(const char* label, const char* value)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);
			BeginDisabled();
			ImGui::InputText(GenerateID(), const_cast<char*>(value), 256, ImGuiInputTextFlags_ReadOnly);
			EndDisabled();

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();
		}

		static bool Property(const char* label, char* value, size_t length)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = ImGui::InputText(GenerateID(), value, length);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, bool& value, const char* helpText = "")
		{
			bool modified = false;

			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			if (std::strlen(helpText) != 0)
			{
				ImGui::SameLine();
				HelpMarker(helpText);
			}
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			modified = ImGui::Checkbox(GenerateID(), &value);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, int8_t& value, int8_t min = 0, int8_t max = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::DragInt8(GenerateID(), &value, 1.0f, min, max);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, int16_t& value, int16_t min = 0, int16_t max = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::DragInt16(GenerateID(), &value, 1.0f, min, max);

			if (!IsItemDisabled())
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, int32_t& value, int32_t min = 0, int32_t max = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::DragInt32(GenerateID(), &value, 1.0f, min, max);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, int64_t& value, int64_t min = 0, int64_t max = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::DragInt64(GenerateID(), &value, 1.0f, min, max);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, uint8_t& value, uint8_t minValue = 0, uint8_t maxValue = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::DragUInt8(GenerateID(), &value, 1.0f, minValue, maxValue);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, uint16_t& value, uint16_t minValue = 0, uint16_t maxValue = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::DragUInt16(GenerateID(), &value, 1.0f, minValue, maxValue);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, uint32_t& value, uint32_t minValue = 0, uint32_t maxValue = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::DragUInt32(GenerateID(), &value, 1.0f, minValue, maxValue);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, uint64_t& value, uint64_t minValue = 0, uint64_t maxValue = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::DragUInt64(GenerateID(), &value, 1.0f, minValue, maxValue);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, float& value, float delta = 0.1f, float min = 0.0f, float max = 0.0f, const char* helpText = "")
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			if (std::strlen(helpText) != 0)
			{
				ImGui::SameLine();
				HelpMarker(helpText);
			}
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::DragFloat(GenerateID(), &value, delta, min, max);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, double& value, float delta = 0.1f, double min = 0.0, double max = 0.0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::DragDouble(GenerateID(), &value, delta, min, max);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, glm::vec2& value, float delta = 0.1f, float min = 0.0f, float max = 0.0f)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = ImGui::DragFloat2(GenerateID(), glm::value_ptr(value), delta, min, max);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, glm::vec3& value, float delta = 0.1f, float min = 0.0f, float max = 0.0f, const char* helpText = "")
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);

			if (std::strlen(helpText) != 0)
			{
				ImGui::SameLine();
				HelpMarker(helpText);
			}

			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = ImGui::DragFloat3(GenerateID(), glm::value_ptr(value), delta, min, max);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool Property(const char* label, glm::vec4& value, float delta = 0.1f, float min = 0.0f, float max = 0.0f)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = ImGui::DragFloat4(GenerateID(), glm::value_ptr(value), delta, min, max);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertySlider(const char* label, int& value, int min, int max)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = ImGui::SliderInt(GenerateID(), &value, min, max);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertySlider(const char* label, float& value, float min, float max)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = ImGui::SliderFloat(GenerateID(), &value, min, max);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertySlider(const char* label, glm::vec2& value, float min, float max)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = ImGui::SliderFloat2(GenerateID(), glm::value_ptr(value), min, max);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertySlider(const char* label, glm::vec3& value, float min, float max)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = ImGui::SliderFloat3(GenerateID(), glm::value_ptr(value), min, max);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertySlider(const char* label, glm::vec4& value, float min, float max)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = ImGui::SliderFloat4(GenerateID(), glm::value_ptr(value), min, max);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertyInput(const char* label, int8_t& value, int8_t step = 1, int8_t stepFast = 1, ImGuiInputTextFlags flags = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::InputInt8(GenerateID(), &value, step, stepFast, flags);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertyInput(const char* label, int16_t& value, int16_t step = 1, int16_t stepFast = 1, ImGuiInputTextFlags flags = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::InputInt16(GenerateID(), &value, step, stepFast, flags);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertyInput(const char* label, int32_t& value, int32_t step = 1, int32_t stepFast = 1, ImGuiInputTextFlags flags = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::InputInt32(GenerateID(), &value, step, stepFast, flags);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertyInput(const char* label, int64_t& value, int64_t step = 1, int64_t stepFast = 1, ImGuiInputTextFlags flags = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::InputInt64(GenerateID(), &value, step, stepFast, flags);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertyInput(const char* label, uint8_t& value, uint8_t step = 1, uint8_t stepFast = 1, ImGuiInputTextFlags flags = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::InputUInt8(GenerateID(), &value, step, stepFast, flags);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertyInput(const char* label, uint16_t& value, uint16_t step = 1, uint16_t stepFast = 1, ImGuiInputTextFlags flags = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::InputUInt16(GenerateID(), &value, step, stepFast, flags);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertyInput(const char* label, uint32_t& value, uint32_t step = 1, uint32_t stepFast = 1, ImGuiInputTextFlags flags = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::InputUInt32(GenerateID(), &value, step, stepFast, flags);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertyInput(const char* label, uint64_t& value, uint64_t step = 1, uint64_t stepFast = 1, ImGuiInputTextFlags flags = 0)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = UI::InputUInt64(GenerateID(), &value, step, stepFast, flags);

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertyColor(const char* label, glm::vec3& value)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = ImGui::ColorEdit3(GenerateID(), glm::value_ptr(value));

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertyColor(const char* label, glm::vec4& value)
		{
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const bool modified = ImGui::ColorEdit4(GenerateID(), glm::value_ptr(value));

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		template<typename TEnum, typename TUnderlying = int32_t>
		static bool PropertyDropdown(const char* label, const char** options, int32_t optionCount, TEnum& selected)
		{
			TUnderlying selectedIndex = (TUnderlying)selected;

			const char* current = options[selectedIndex];
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			bool modified = false;

			const std::string id = "##" + std::string(label);
			if (ImGui::BeginCombo(id.c_str(), current))
			{
				for (int i = 0; i < optionCount; i++)
				{
					const bool is_selected = (current == options[i]);
					if (ImGui::Selectable(options[i], is_selected))
					{
						current = options[i];
						selected = (TEnum)i;
						modified = true;
					}
					if (is_selected)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertyDropdown(const char* label, const char** options, int32_t optionCount, int32_t* selected)
		{
			const char* current = options[*selected];
			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			bool modified = false;

			const std::string id = "##" + std::string(label);
			if (ImGui::BeginCombo(id.c_str(), current))
			{
				for (int i = 0; i < optionCount; i++)
				{
					const bool is_selected = (current == options[i]);
					if (ImGui::Selectable(options[i], is_selected))
					{
						current = options[i];
						*selected = i;
						modified = true;
					}
					if (is_selected)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		static bool PropertyDropdownNoLabel(const char* strID, const char** options, int32_t optionCount, int32_t* selected)
		{
			const char* current = options[*selected];
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			bool changed = false;

			const std::string id = "##" + std::string(strID);
			if (ImGui::BeginCombo(id.c_str(), current))
			{
				for (int i = 0; i < optionCount; i++)
				{
					const bool is_selected = (current == options[i]);
					if (ImGui::Selectable(options[i], is_selected))
					{
						current = options[i];
						*selected = i;
						changed = true;
					}
					if (is_selected)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return changed;
		}

		static bool PropertyDropdownNoLabel(const char* strID, const std::vector<std::string>& options, int32_t* selected, bool advanceColumn = true, bool fullWidth = true)
		{
			const char* current = options[*selected].c_str();
			ShiftCursorY(4.0f);

			if (fullWidth)
			{
				ImGui::PushItemWidth(-1);
			}

			bool changed = false;

			if (IsItemDisabled())
			{
				ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
			}

			if ((GImGui->CurrentItemFlags & ImGuiItemFlags_MixedValue) != 0)
			{
				current = "---";
			}

			const std::string id = "##" + std::string(strID);
			if (ImGui::BeginCombo(id.c_str(), current))
			{
				for (int i = 0; i < options.size(); i++)
				{
					const bool is_selected = (current == options[i]);
					if (ImGui::Selectable(options[i].c_str(), is_selected))
					{
						current = options[i].c_str();
						*selected = i;
						changed = true;
					}
					if (is_selected)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}

			if (IsItemDisabled())
			{
				ImGui::PopStyleVar();
			}

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			if (fullWidth)
			{
				ImGui::PopItemWidth();
			}

			if (advanceColumn)
			{
				ImGui::NextColumn();
				Draw::Underline();
			}

			return changed;
		}

		static bool PropertyDropdown(const char* label, const std::vector<std::string>& options, int32_t optionCount, int32_t* selected)
		{
			const char* current = options[*selected].c_str();

			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			bool modified = false;

			const std::string id = "##" + std::string(label);
			if (ImGui::BeginCombo(id.c_str(), current))
			{
				for (int i = 0; i < optionCount; i++)
				{
					const bool is_selected = (current == options[i]);
					if (ImGui::Selectable(options[i].c_str(), is_selected))
					{
						current = options[i].c_str();
						*selected = i;
						modified = true;
					}
					if (is_selected)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return modified;
		}

		enum class PropertyAssetReferenceError
		{
			None = 0, InvalidMetadata
		};

		// TODO(Yan): move this somewhere better when restructuring API
		static AssetHandle s_PropertyAssetReferenceAssetHandle;

		struct PropertyAssetReferenceSettings
		{
			bool AdvanceToNextColumn = true;
			bool NoItemSpacing = false; // After label
			float WidthOffset = 0.0f;
			bool AllowMemoryOnlyAssets = false;
			ImVec4 ButtonLabelColor = ImGui::ColorConvertU32ToFloat4(Colors::Theme::text);
			bool ShowFullFilePath = false;
		};

		template<typename T>
		static bool PropertyAssetReference(const char* label, AssetHandle& outHandle, PropertyAssetReferenceError* outError = nullptr, const PropertyAssetReferenceSettings& settings = PropertyAssetReferenceSettings())
		{
			bool modified = false;
			if (outError)
			{
				*outError = PropertyAssetReferenceError::None;
			}

			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			{
				const ImVec2 originalButtonTextAlign = ImGui::GetStyle().ButtonTextAlign;
				ImGui::GetStyle().ButtonTextAlign = { 0.0f, 0.5f };
				float width = ImGui::GetContentRegionAvail().x - settings.WidthOffset;
				float itemHeight = 28.0f;

				std::string buttonText = "Null";
				if (AssetManager::IsAssetHandleValid(outHandle))
				{
					auto object = AssetManager::GetAsset<T>(outHandle);
					if (object && !object->IsFlagSet(AssetFlag::Missing))
					{
						if (settings.ShowFullFilePath)
							buttonText = AssetManager::GetMetadata(outHandle).FilePath.string();
						else
							buttonText = AssetManager::GetMetadata(outHandle).FilePath.stem().string();
					}
					else
					{
						buttonText = "Missing";
					}
				}

				if ((GImGui->CurrentItemFlags & ImGuiItemFlags_MixedValue) != 0)
				{
					buttonText = "---";
				}

				// PropertyAssetReference could be called multiple times in same "context"
				// and so we need a unique id for the asset search popup each time.
				// notes
				// - don't use GenerateID(), that's inviting id clashes, which would be super confusing.
				// - don't store return from GenerateLabelId in a const char* here. Because its pointing to an internal
				//   buffer which may get overwritten by the time you want to use it later on.
				const std::string assetSearchPopupID = GenerateLabelID("ARSP");

				ImGui::PushStyleColor(ImGuiCol_Text, settings.ButtonLabelColor);
				if (ImGui::Button(GenerateLabelID(buttonText), { width, itemHeight }))
				{
					ImGui::OpenPopup(assetSearchPopupID.c_str());
				}
				ImGui::PopStyleColor();
				ImGui::GetStyle().ButtonTextAlign = originalButtonTextAlign;

				bool clear = false;
				if (Almond::UI::Widgets::AssetSearchPopup(assetSearchPopupID.c_str(), T::GetStaticType(), outHandle, settings.AllowMemoryOnlyAssets, &clear))
				{
					if (clear)
					{
						outHandle = 0;
					}
					modified = true;
					s_PropertyAssetReferenceAssetHandle = outHandle;
				}
			}

			if (ImGui::BeginDragDropTarget())
			{
				if (const auto data = ImGui::AcceptDragDropPayload("asset_payload"))
				{
					const AssetHandle assetHandle = *static_cast<AssetHandle*>(data->Data);
					s_PropertyAssetReferenceAssetHandle = assetHandle;
					const auto& metadata = AssetManager::GetMetadata(assetHandle);

					if (metadata.Type == T::GetStaticType())
					{
						outHandle = assetHandle;
						modified = true;
					}
				}
			}

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			if (settings.AdvanceToNextColumn)
			{
				ImGui::NextColumn();
				Draw::Underline();
			}

			return modified;
		}

		template<AssetType... TAssetTypes>
		static bool PropertyMultiAssetReference(const char* label, AssetHandle& outHandle, PropertyAssetReferenceError* outError = nullptr, const PropertyAssetReferenceSettings& settings = PropertyAssetReferenceSettings())
		{
			bool modified = false;
			if (outError)
			{
				*outError = PropertyAssetReferenceError::None;
			}

			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const std::initializer_list<AssetType> assetTypes = { TAssetTypes... };

			{
				const ImVec2 originalButtonTextAlign = ImGui::GetStyle().ButtonTextAlign;
				ImGui::GetStyle().ButtonTextAlign = { 0.0f, 0.5f };
				float width = ImGui::GetContentRegionAvail().x - settings.WidthOffset;
				float itemHeight = 28.0f;

				std::string buttonText = "Null";
				if (AssetManager::IsAssetHandleValid(outHandle))
				{
					auto object = AssetManager::GetAsset<Asset>(outHandle);
					if (object && !object->IsFlagSet(AssetFlag::Missing))
					{
						if (settings.ShowFullFilePath)
						{
							buttonText = AssetManager::GetMetadata(outHandle).FilePath.string();
						}
						else
						{
							buttonText = AssetManager::GetMetadata(outHandle).FilePath.stem().string();
						}
					}
					else
					{
						buttonText = "Missing";
					}
				}

				if ((GImGui->CurrentItemFlags & ImGuiItemFlags_MixedValue) != 0)
				{
					buttonText = "---";
				}

				// PropertyAssetReference could be called multiple times in same "context"
				// and so we need a unique id for the asset search popup each time.
				// notes
				// - don't use GenerateID(), that's inviting id clashes, which would be super confusing.
				// - don't store return from GenerateLabelId in a const char* here. Because its pointing to an internal
				//   buffer which may get overwritten by the time you want to use it later on.
				const std::string assetSearchPopupID = GenerateLabelID("ARSP");

				ImGui::PushStyleColor(ImGuiCol_Text, settings.ButtonLabelColor);
				if (ImGui::Button(GenerateLabelID(buttonText), { width, itemHeight }))
				{
					ImGui::OpenPopup(assetSearchPopupID.c_str());
				}
				ImGui::PopStyleColor();
				ImGui::GetStyle().ButtonTextAlign = originalButtonTextAlign;

				bool clear = false;
				if (Almond::UI::Widgets::AssetSearchPopup(assetSearchPopupID.c_str(), outHandle, &clear, "Search Assets", ImVec2{ 250.0f, 350.0f }, assetTypes))
				{
					if (clear)
					{
						outHandle = 0;
					}
					modified = true;
					s_PropertyAssetReferenceAssetHandle = outHandle;
				}
			}

			if (ImGui::BeginDragDropTarget())
			{
				if (const auto data = ImGui::AcceptDragDropPayload("asset_payload"))
				{
					const AssetHandle assetHandle = *static_cast<AssetHandle*>(data->Data);
					s_PropertyAssetReferenceAssetHandle = assetHandle;
					const auto& metadata = AssetManager::GetMetadata(assetHandle);

					for (const AssetType type : assetTypes)
					{
						if (metadata.Type == type)
						{
							outHandle = assetHandle;
							modified = true;
							break;
						}
					}
				}
			}

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			if (settings.AdvanceToNextColumn)
			{
				ImGui::NextColumn();
				Draw::Underline();
			}

			return modified;
		}


		template<typename TAssetType, typename TConversionType, typename Fn>
		static bool PropertyAssetReferenceWithConversion(const char* label, AssetHandle& outHandle, Fn&& conversionFunc, PropertyAssetReferenceError* outError = nullptr, const PropertyAssetReferenceSettings& settings = PropertyAssetReferenceSettings())
		{
			bool succeeded = false;
			if (outError)
			{
				*outError = PropertyAssetReferenceError::None;
			}

			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const ImVec2 originalButtonTextAlign = ImGui::GetStyle().ButtonTextAlign;
			ImGui::GetStyle().ButtonTextAlign = { 0.0f, 0.5f };
			float width = ImGui::GetContentRegionAvail().x - settings.WidthOffset;
			UI::PushID();

			float itemHeight = 28.0f;

			std::string buttonText = "Null";

			if (AssetManager::IsAssetHandleValid(outHandle))
			{
				auto object = AssetManager::GetAsset<TAssetType>(outHandle);
				if (object && !object->IsFlagSet(AssetFlag::Missing))
				{
					buttonText = AssetManager::GetMetadata(outHandle).FilePath.stem().string();
				}
				else
				{
					buttonText = "Missing";
				}
			}

			if ((GImGui->CurrentItemFlags & ImGuiItemFlags_MixedValue) != 0)
			{
				buttonText = "---";
			}

			// PropertyAssetReferenceWithConversion could be called multiple times in same "context"
			// and so we need a unique id for the asset search popup each time.
			// notes
			// - don't use GenerateID(), that's inviting id clashes, which would be super confusing.
			// - don't store return from GenerateLabelId in a const char* here. Because its pointing to an internal
			//   buffer which may get overwritten by the time you want to use it later on.
			const std::string assetSearchPopupID = GenerateLabelID("ARWCSP");

			if (ImGui::Button(GenerateLabelID(buttonText), { width, itemHeight }))
			{
				ImGui::OpenPopup(assetSearchPopupID.c_str());
			}
			ImGui::GetStyle().ButtonTextAlign = originalButtonTextAlign;

			AssetHandle assetHandle = outHandle;

			bool clear = false;
			if (Almond::UI::Widgets::AssetSearchPopup(assetSearchPopupID.c_str(), assetHandle, &clear, "Search Assets", ImVec2(250.0f, 350.0f), { TConversionType::GetStaticType(), TAssetType::GetStaticType() }))
			{
				if (clear)
				{
					outHandle = 0;
					assetHandle = 0;
					succeeded = true;
				}
			}
			UI::PopID();

			if (ImGui::BeginDragDropTarget())
			{
				if (const auto data = ImGui::AcceptDragDropPayload("asset_payload"))
				{
					assetHandle = *static_cast<AssetHandle*>(data->Data);
				}
			}

			if (assetHandle != outHandle && assetHandle != 0)
			{
				s_PropertyAssetReferenceAssetHandle = assetHandle;

				if (Ref<Asset> asset = AssetManager::GetAsset<Asset>(assetHandle))
				{
					// No conversion necessary 
					if (asset->GetAssetType() == TAssetType::GetStaticType())
					{
						outHandle = assetHandle;
						succeeded = true;
					}
					// Convert
					else if (asset->GetAssetType() == TConversionType::GetStaticType())
					{
						conversionFunc(asset.As<TConversionType>());
						succeeded = false; // Must be handled my conversion function
					}
				}
				else
				{
					if (outError)
					{
						*outError = PropertyAssetReferenceError::InvalidMetadata;
					}
				}
			}


			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();
			Draw::Underline();

			return succeeded;
		}

		static bool PropertyEntityReference(const char* label, UUID& entityID, Ref<Scene> currentScene)
		{
			bool receivedValidEntity = false;

			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const ImVec2 originalButtonTextAlign = ImGui::GetStyle().ButtonTextAlign;
			{
				ImGui::GetStyle().ButtonTextAlign = { 0.0f, 0.5f };
				float width = ImGui::GetContentRegionAvail().x;
				float itemHeight = 28.0f;

				std::string buttonText = "Null";

				if (Entity entity = currentScene->TryGetEntityWithUUID(entityID))
				{
					buttonText = entity.GetComponent<TagComponent>().Tag;
				}

				if ((GImGui->CurrentItemFlags & ImGuiItemFlags_MixedValue) != 0)
				{
					buttonText = "---";
				}

				ImGui::Button(GenerateLabelID(buttonText), { width, itemHeight });
			}
			ImGui::GetStyle().ButtonTextAlign = originalButtonTextAlign;

			if (ImGui::BeginDragDropTarget())
			{
				if (const auto data = ImGui::AcceptDragDropPayload("scene_entity_hierarchy"))
				{
					entityID = *static_cast<UUID*>(data->Data);
					receivedValidEntity = true;
				}

				ImGui::EndDragDropTarget();
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();

			return receivedValidEntity;
		}

		/// <summary>
		/// Same as PropertyEntityReference, except you can pass in components that the entity is required to have.
		/// </summary>
		/// <typeparam name="...TComponents"></typeparam>
		/// <param name="label"></param>
		/// <param name="entityID"></param>
		/// <param name="context"></param>
		/// <param name="requiresAllComponents">If true, the entity <b>MUST</b> have all of the components. If false the entity must have only one</param>
		/// <returns></returns>
		template<typename... TComponents>
		static bool PropertyEntityReferenceWithComponents(const char* label, UUID& entityID, Ref<Scene> context, bool requiresAllComponents = true)
		{
			bool receivedValidEntity = false;

			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);

			const ImVec2 originalButtonTextAlign = ImGui::GetStyle().ButtonTextAlign;
			{
				ImGui::GetStyle().ButtonTextAlign = { 0.0f, 0.5f };
				float width = ImGui::GetContentRegionAvail().x;
				float itemHeight = 28.0f;

				std::string buttonText = "Null";

				if (Entity entity = context->TryGetEntityWithUUID(entityID))
				{
					buttonText = entity.GetComponent<TagComponent>().Tag;
				}

				if ((GImGui->CurrentItemFlags & ImGuiItemFlags_MixedValue) != 0)
				{
					buttonText = "---";
				}

				ImGui::Button(GenerateLabelID(buttonText), { width, itemHeight });
			}
			ImGui::GetStyle().ButtonTextAlign = originalButtonTextAlign;

			if (ImGui::BeginDragDropTarget())
			{
				if (const auto data = ImGui::AcceptDragDropPayload("scene_entity_hierarchy"))
				{
					const UUID tempID = *static_cast<UUID*>(data->Data);
					Entity temp = context->TryGetEntityWithUUID(tempID);

					if (requiresAllComponents)
					{
						if (temp.HasComponent<TComponents...>())
						{
							entityID = tempID;
							receivedValidEntity = true;
						}
					}
					else
					{
						if (temp.HasAny<TComponents...>())
						{
							entityID = tempID;
							receivedValidEntity = true;
						}
					}
				}

				ImGui::EndDragDropTarget();
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();

			return receivedValidEntity;
		}

		template<typename T, typename Fn>
		static bool PropertyAssetReferenceTarget(const char* label, const char* assetName, AssetHandle& outHandle, Fn&& targetFunc, const PropertyAssetReferenceSettings& settings = PropertyAssetReferenceSettings())
		{
			bool modified = false;

			ShiftCursor(10.0f, 9.0f);
			ImGui::Text(label);
			ImGui::NextColumn();
			ShiftCursorY(4.0f);
			ImGui::PushItemWidth(-1);
			if (settings.NoItemSpacing)
			{
				ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, { 0.0f, 0.0f });
			}

			const ImVec2 originalButtonTextAlign = ImGui::GetStyle().ButtonTextAlign;
			ImGui::GetStyle().ButtonTextAlign = { 0.0f, 0.5f };
			float width = ImGui::GetContentRegionAvail().x - settings.WidthOffset;
			UI::PushID();

			float itemHeight = 28.0f;

			std::string buttonText = "Null";

			if (AssetManager::IsAssetHandleValid(outHandle))
			{
				auto source = AssetManager::GetAsset<T>(outHandle);
				if (source && !source->IsFlagSet(AssetFlag::Missing))
				{
					if (assetName)
					{
						buttonText = assetName;
					}
					else
					{
						buttonText = AssetManager::GetMetadata(outHandle).FilePath.stem().string();
						assetName = buttonText.c_str();
					}
				}
				else
				{
					buttonText = "Missing";
				}
			}

			if ((GImGui->CurrentItemFlags & ImGuiItemFlags_MixedValue) != 0)
			{
				buttonText = "---";
			}

			// PropertyAssetReferenceTarget could be called multiple times in same "context"
			// and so we need a unique id for the asset search popup each time.
			// notes
			// - don't use GenerateID(), that's inviting id clashes, which would be super confusing.
			// - don't store return from GenerateLabelId in a const char* here. Because its pointing to an internal
			//   buffer which may get overwritten by the time you want to use it later on.
			const std::string assetSearchPopupID = GenerateLabelID("ARTSP");

			if (ImGui::Button(GenerateLabelID(buttonText), { width, itemHeight }))
			{
				ImGui::OpenPopup(assetSearchPopupID.c_str());
			}
			ImGui::GetStyle().ButtonTextAlign = originalButtonTextAlign;

			bool clear = false;
			if (Almond::UI::Widgets::AssetSearchPopup(assetSearchPopupID.c_str(), T::GetStaticType(), outHandle, &clear))
			{
				if (clear)
				{
					outHandle = 0;
				}

				targetFunc(AssetManager::GetAsset<T>(outHandle));
				modified = true;
			}

			UI::PopID();

			if (ImGui::BeginDragDropTarget())
			{
				if (const auto data = ImGui::AcceptDragDropPayload("asset_payload"))
				{
					const AssetHandle assetHandle = *static_cast<AssetHandle*>(data->Data);
					s_PropertyAssetReferenceAssetHandle = assetHandle;
					Ref<Asset> asset = AssetManager::GetAsset<Asset>(assetHandle);
					if (asset && asset->GetAssetType() == T::GetStaticType())
					{
						targetFunc(asset.As<T>());
						modified = true;
					}
				}
			}

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			ImGui::PopItemWidth();
			if (settings.AdvanceToNextColumn)
			{
				ImGui::NextColumn();
				Draw::Underline();
			}
			if (settings.NoItemSpacing)
			{
				ImGui::PopStyleVar();
			}
			return modified;
		}

		// To be used in conjunction with AssetSearchPopup. Call ImGui::OpenPopup for AssetSearchPopup if this is clicked.
		// Alternatively the click can be used to clear the reference.
		template<typename TAssetType>
		static bool AssetReferenceDropTargetButton(const char* label, Ref<TAssetType>& object, AssetType supportedType, bool& assetDropped, bool dropTargetEnabled = true)
		{
			bool clicked = false;

			UI::ScopedStyle(ImGuiStyleVar_FrameBorderSize, 0.0f);
			UI::ScopedColor bg(ImGuiCol_Button, Colors::Theme::propertyField);
			UI::ScopedColor bgH(ImGuiCol_ButtonHovered, Colors::Theme::propertyField);
			UI::ScopedColor bgA(ImGuiCol_ButtonActive, Colors::Theme::propertyField);

			UI::PushID();

			// For some reason ImGui handles button's width differently
			// So need to manually set it if the user has pushed item width
			const auto* window = ImGui::GetCurrentWindow();
			const bool itemWidthChanged = !window->DC.ItemWidthStack.empty();
			const float buttonWidth = itemWidthChanged ? window->DC.ItemWidth : 0.0f;

			if (object)
			{
				if (!object->IsFlagSet(AssetFlag::Missing))
				{
					auto assetFileName = AssetManager::GetMetadata(object->Handle).FilePath.stem().string();

					if ((GImGui->CurrentItemFlags & ImGuiItemFlags_MixedValue) != 0)
					{
						assetFileName = "---";
					}

					if (ImGui::Button(const_cast<char*>(assetFileName.c_str()), { buttonWidth, 0.0f }))
					{
						clicked = true;
					}
				}
				else
				{
					if ((GImGui->CurrentItemFlags & ImGuiItemFlags_MixedValue) != 0)
					{
						UI::ScopedColor text(ImGuiCol_Text, ImVec4(0.9f, 0.4f, 0.3f, 1.0f));
						if (ImGui::Button("---", { buttonWidth, 0.0f }))
						{
							clicked = true;
						}
					}
					else
					{
						UI::ScopedColor text(ImGuiCol_Text, ImVec4(0.9f, 0.4f, 0.3f, 1.0f));
						if (ImGui::Button("Missing", { buttonWidth, 0.0f }))
						{
							clicked = true;
						}
					}
				}
			}
			else
			{
				if ((GImGui->CurrentItemFlags & ImGuiItemFlags_MixedValue) != 0)
				{
					UI::ScopedColor text(ImGuiCol_Text, Colors::Theme::muted);
					if (ImGui::Button("---", { buttonWidth, 0.0f }))
					{
						clicked = true;
					}
				}
				else
				{
					UI::ScopedColor text(ImGuiCol_Text, Colors::Theme::muted);
					if (ImGui::Button("Select Asset", { buttonWidth, 0.0f }))
					{
						clicked = true;
					}
				}
			}

			UI::PopID();

			if (dropTargetEnabled)
			{
				if (ImGui::BeginDragDropTarget())
				{
					if (const auto data = ImGui::AcceptDragDropPayload("asset_payload"))
					{
						const AssetHandle assetHandle = *static_cast<AssetHandle*>(data->Data);
						Ref<Asset> asset = AssetManager::GetAsset<Asset>(assetHandle);
						if (asset && asset->GetAssetType() == supportedType)
						{
							object = asset.As<TAssetType>();
							assetDropped = true;
						}
					}
				}
			}

			return clicked;
		}

		static bool DrawComboPreview(const char* preview, float width = 100.0f)
		{
			bool pressed = false;

			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
			ImGui::BeginHorizontal("horizontal_node_layout", ImVec2(width, 0.0f));
			ImGui::PushItemWidth(90.0f);
			ImGui::InputText("##selected_asset", const_cast<char*>(preview), 512, ImGuiInputTextFlags_ReadOnly);
			pressed = ImGui::IsItemClicked();
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(10.0f);
			pressed = ImGui::ArrowButton("combo_preview_button", ImGuiDir_Down) || pressed;
			ImGui::PopItemWidth();

			ImGui::EndHorizontal();
			ImGui::PopStyleVar();

			return pressed;
		}

		template<typename TAssetType>
		static bool PropertyAssetDropdown(const char* label, Ref<TAssetType>& object, const ImVec2& size, AssetHandle* selected)
		{
			bool modified = false;
			std::string preview;
			float itemHeight = size.y / 10.0f;

			if (AssetManager::IsAssetHandleValid(*selected))
			{
				object = AssetManager::GetAsset<TAssetType>(*selected);
			}

			if (object)
			{
				if (!object->IsFlagSet(AssetFlag::Missing))
				{
					preview = AssetManager::GetMetadata(object->Handle).FilePath.stem().string();
				}
				else
				{
					preview = "Missing";
				}
			}
			else
			{
				preview = "Null";
			}

			auto& assets = AssetManager::GetLoadedAssets();
			AssetHandle current = *selected;

			ImGui::SetNextWindowSize(size);
			if (UI::BeginPopup(label, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize))
			{
				ImGui::SetKeyboardFocusHere(0);

				for (auto& [handle, asset] : assets)
				{
					if (asset->GetAssetType() != TAssetType::GetStaticType()) continue;

					auto& metadata = AssetManager::GetMetadata(handle);

					const bool is_selected = (current == handle);
					if (ImGui::Selectable(metadata.FilePath.string().c_str(), is_selected))
					{
						current = handle;
						*selected = handle;
						modified = true;
					}
					if (is_selected)
					{
						ImGui::SetItemDefaultFocus();
					}
				}

				UI::EndPopup();
			}

			return modified;
		}

		static void EndPropertyGrid()
		{
			ImGui::Columns(1);
			UI::Draw::Underline();
			ImGui::PopStyleVar(2); // ItemSpacing, FramePadding
			UI::ShiftCursorY(18.0f);
			PopID();
		}

		static bool BeginTreeNode(const char* name, bool defaultOpen = true)
		{
			ImGuiTreeNodeFlags treeNodeFlags = ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_FramePadding;
			if (defaultOpen)
			{
				treeNodeFlags |= ImGuiTreeNodeFlags_DefaultOpen;
			}

			return ImGui::TreeNodeEx(name, treeNodeFlags);
		}

		static void EndTreeNode()
		{
			ImGui::TreePop();
		}

		static int s_CheckboxCount = 0;

		static void BeginCheckboxGroup(const char* label)
		{
			ImGui::Text(label);
			ImGui::NextColumn();
			ImGui::PushItemWidth(-1);
		}

		static bool PropertyCheckboxGroup(const char* label, bool& value)
		{
			bool modified = false;

			if (++s_CheckboxCount > 1)
			{
				ImGui::SameLine();
			}

			ImGui::Text(label);
			ImGui::SameLine();

			if (ImGui::Checkbox(GenerateID(), &value))
			{
				modified = true;
			}

			if (!IsItemDisabled())
			{
				DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
			}

			return modified;
		}

		static bool Button(const char* label, const ImVec2& size = ImVec2(0, 0))
		{
			const bool result = ImGui::Button(label, size);
			ImGui::NextColumn();
			return result;
		}

		static void EndCheckboxGroup()
		{
			ImGui::PopItemWidth();
			ImGui::NextColumn();
			s_CheckboxCount = 0;
		}

		enum class FieldDisableCondition
		{
			Never, NotWritable, Always
		};

		// static bool DrawFieldValue(Ref<Scene> sceneContext, const std::string& fieldName, Ref<FieldStorage>& storage, GCHandle managedInstance)
		// {
		// 	ManagedField* field = storage->GetField();
		//
		// 	float min = 0.0f;
		// 	float max = 0.0f;
		//
<<<<<<< HEAD
		// 	if (field->HasAttribute("Almond.ClampValueAttribute"))
		// 	{
		// 		MonoObject* attr = field->GetAttribute("Almond.ClampValueAttribute");
		// 		min = AL_FIELD_VALUE("Almond.ClampValueAttribute", "Min", float, attr);
		// 		max = AL_FIELD_VALUE("Almond.ClampValueAttribute", "Max", float, attr);
=======
		// 	if (field->HasAttribute("Hazel.ClampValueAttribute"))
		// 	{
		// 		MonoObject* attr = field->GetAttribute("Hazel.ClampValueAttribute");
		// 		min = AL_FIELD_VALUE("Hazel.ClampValueAttribute", "Min", float, attr);
		// 		max = AL_FIELD_VALUE("Hazel.ClampValueAttribute", "Max", float, attr);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
		// 	}
		//
		// 	std::string id = fmt::format("{0}-{1}", fieldName, field->ID);
		// 	ImGui::PushID(id.c_str());
		//
		// 	bool result = false;
		//
		// 	switch (storage->GetType().NativeType)
		// 	{
		// 		case UnmanagedType::Bool:
		// 		{
		// 			bool value = storage->GetValue<bool>(managedInstance);
		// 			if (Property(fieldName.c_str(), value))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::Int8:
		// 		{
		// 			int8_t value = storage->GetValue<int8_t>(managedInstance);
		// 			if (Property(fieldName.c_str(), value, static_cast<int8_t>(min), static_cast<int8_t>(max)))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::Int16:
		// 		{
		// 			int16_t value = storage->GetValue<int16_t>(managedInstance);
		// 			if (Property(fieldName.c_str(), value, static_cast<int16_t>(min), static_cast<int16_t>(max)))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::Int32:
		// 		{
		// 			int32_t value = storage->GetValue<int32_t>(managedInstance);
		// 			if (Property(fieldName.c_str(), value, static_cast<int32_t>(min), static_cast<int32_t>(max)))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::Int64:
		// 		{
		// 			int64_t value = storage->GetValue<int64_t>(managedInstance);
		// 			if (Property(fieldName.c_str(), value, static_cast<int64_t>(min), static_cast<int64_t>(max)))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::UInt8:
		// 		{
		// 			uint8_t value = storage->GetValue<uint8_t>(managedInstance);
		// 			if (Property(fieldName.c_str(), value, static_cast<uint8_t>(min), static_cast<uint8_t>(max)))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::UInt16:
		// 		{
		// 			uint16_t value = storage->GetValue<uint16_t>(managedInstance);
		// 			if (Property(fieldName.c_str(), value, static_cast<uint16_t>(min), static_cast<uint16_t>(max)))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::UInt32:
		// 		{
		// 			uint32_t value = storage->GetValue<uint32_t>(managedInstance);
		// 			if (Property(fieldName.c_str(), value, static_cast<uint32_t>(min), static_cast<uint32_t>(max)))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::UInt64:
		// 		{
		// 			uint64_t value = storage->GetValue<uint64_t>(managedInstance);
		// 			if (Property(fieldName.c_str(), value, static_cast<uint64_t>(min), static_cast<uint64_t>(max)))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::Float:
		// 		{
		// 			float value = storage->GetValue<float>(managedInstance);
		// 			if (Property(fieldName.c_str(), value, min, max))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::Double:
		// 		{
		// 			double value = storage->GetValue<double>(managedInstance);
		// 			if (Property(fieldName.c_str(), value, static_cast<double>(min), static_cast<double>(max)))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::String:
		// 		{
		// 			const std::string value = storage->GetValue<std::string>(managedInstance);
		// 			char buffer[256] = {};
		// 			memcpy(buffer, value.c_str(), value.length());
		// 			if (Property(fieldName.c_str(), buffer, 256))
		// 			{
		// 				storage->SetValue<std::string>(managedInstance, buffer);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::Vector2:
		// 		{
		// 			glm::vec2 value = storage->GetValue<glm::vec2>(managedInstance);
		// 			if (Property(fieldName.c_str(), value, min, max))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::Vector3:
		// 		{
		// 			glm::vec3 value = storage->GetValue<glm::vec3>(managedInstance);
		// 			if (Property(fieldName.c_str(), value, min, max))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::Vector4:
		// 		{
		// 			glm::vec4 value = storage->GetValue<glm::vec4>(managedInstance);
		// 			if (Property(fieldName.c_str(), value, min, max))
		// 			{
		// 				storage->SetValue(managedInstance, value);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::Entity:
		// 		{
		// 			UUID uuid = storage->GetValue<UUID>(managedInstance);
		// 			if (PropertyEntityReference(fieldName.c_str(), uuid, sceneContext))
		// 			{
		// 				storage->SetValue(managedInstance, uuid);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::Mesh:
		// 		{
		// 			AssetHandle handle = storage->GetValue<AssetHandle>(managedInstance);
		// 			if (PropertyAssetReference<Mesh>(fieldName.c_str(), handle))
		// 			{
		// 				storage->SetValue(managedInstance, handle);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::StaticMesh:
		// 		{
		// 			AssetHandle handle = storage->GetValue<AssetHandle>(managedInstance);
		// 			if (PropertyAssetReference<StaticMesh>(fieldName.c_str(), handle))
		// 			{
		// 				storage->SetValue(managedInstance, handle);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::Material:
		// 		{
		// 			AssetHandle handle = storage->GetValue<AssetHandle>(managedInstance);
		// 			if (PropertyAssetReference<MaterialAsset>(fieldName.c_str(), handle))
		// 			{
		// 				storage->SetValue(managedInstance, handle);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 		case UnmanagedType::PhysicsMaterial:
		// 		{
		// 			AssetHandle handle = storage->GetValue<AssetHandle>(managedInstance);
		// 			if (PropertyAssetReference<PhysicsMaterial>(fieldName.c_str(), handle))
		// 			{
		// 				storage->SetValue(managedInstance, handle);
		// 				result = true;
		// 			}
		// 			break;
		// 		}
		// 	}
		//
		// 	ImGui::PopID();
		//
		// 	return result;
		// }

		// template<typename T>
		// static bool PropertyAssetReferenceArray(const char* label, AssetHandle& outHandle, ManagedArray& array, uintptr_t index, intptr_t& elementToRemove)
		// {
		// 	bool modified = false;
		//
		// 	ImGuiStyle& style = ImGui::GetStyle();
		//
		// 	ShiftCursor(10.0f, 9.0f);
		// 	ImGui::Text(label);
		// 	ImGui::NextColumn();
		// 	ShiftCursorY(4.0f);
		// 	ImGui::PushItemWidth(-1);
		//
		// 	const float buttonSize = ImGui::GetFrameHeight();
		// 	float itemWidth = ImMax(1.0f, ImGui::CalcItemWidth() - (buttonSize + style.ItemInnerSpacing.x));
		// 	ImGui::SetNextItemWidth(itemWidth);
		//
		// 	{
		// 		const ImVec2 originalButtonTextAlign = style.ButtonTextAlign;
		// 		ImGui::GetStyle().ButtonTextAlign = { 0.0f, 0.5f };
		// 		float itemHeight = 28.0f;
		//
		// 		std::string buttonText = "Null";
		// 		if (AssetManager::IsAssetHandleValid(outHandle))
		// 		{
		// 			auto object = AssetManager::GetAsset<T>(outHandle);
		// 			if (object && !object->IsFlagSet(AssetFlag::Missing))
		// 			{
		// 				buttonText = AssetManager::GetMetadata(outHandle).FilePath.stem().string();
		// 			}
		// 			else
		// 			{
		// 				buttonText = "Missing";
		// 			}
		// 		}
		//
		// 		// PropertyAssetReferenceTarget could be called multiple times in same "context"
		// 		// and so we need a unique id for the asset search popup each time.
		// 		// notes
		// 		// - don't use GenerateID(), that's inviting id clashes, which would be super confusing.
		// 		// - don't store return from GenerateLabelId in a const char* here. Because its pointing to an internal
		// 		//   buffer which may get overwritten by the time you want to use it later on.
		// 		const std::string assetSearchPopupID = GenerateLabelID("ARTSP");
		//
		// 		if (ImGui::Button(GenerateLabelID(buttonText), { itemWidth, itemHeight }))
		// 		{
		// 			ImGui::OpenPopup(assetSearchPopupID.c_str());
		// 		}
		// 		ImGui::GetStyle().ButtonTextAlign = originalButtonTextAlign;
		//
		// 		bool clear = false;
		// 		if (Widgets::AssetSearchPopup(assetSearchPopupID.c_str(), T::GetStaticType(), outHandle, &clear))
		// 		{
		// 			if (clear)
		// 			{
		// 				outHandle = 0;
		// 			}
		// 			modified = true;
		// 		}
		// 	}
		//
		// 	if (ImGui::BeginDragDropTarget())
		// 	{
		// 		if (const auto data = ImGui::AcceptDragDropPayload("asset_payload"))
		// 		{
		// 			const AssetHandle assetHandle = *static_cast<AssetHandle*>(data->Data);
		// 			s_PropertyAssetReferenceAssetHandle = assetHandle;
		// 			const auto& metadata = AssetManager::GetMetadata(assetHandle);
		//
		// 			if (metadata.Type == T::GetStaticType())
		// 			{
		// 				outHandle = assetHandle;
		// 				modified = true;
		// 			}
		// 		}
		// 	}
		//
		// 	if (modified)
		// 	{
		// 		array.Set<uint64_t>(index, outHandle);
		// 	}
		//
		// 	const ImVec2 backupFramePadding = style.FramePadding;
		// 	style.FramePadding.x = style.FramePadding.y;
		// 	ImGui::SameLine(0, style.ItemInnerSpacing.x);
		//
		// 	if (ImGui::Button(GenerateLabelID("x"), ImVec2(buttonSize, buttonSize)))
		// 	{
		// 		elementToRemove = index;
		// 	}
		//
		// 	style.FramePadding = backupFramePadding;
		//
		// 	if (!IsItemDisabled())
		// 	{
		// 		DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
		// 	}
		//
		// 	ImGui::PopItemWidth();
		// 	ImGui::NextColumn();
		//
		// 	return modified;
		// }

		// static bool PropertyEntityReferenceArray(const char* label, UUID& entityID, Ref<Scene> context, ManagedArray& array, uintptr_t index, intptr_t& elementToRemove)
		// {
		// 	bool receivedValidEntity = false;
		//
		// 	ImGuiStyle& style = ImGui::GetStyle();
		//
		// 	ShiftCursor(10.0f, 9.0f);
		// 	ImGui::Text(label);
		// 	ImGui::NextColumn();
		// 	ShiftCursorY(4.0f);
		// 	ImGui::PushItemWidth(-1);
		//
		// 	const float buttonSize = ImGui::GetFrameHeight();
		// 	const float itemWidth = ImMax(1.0f, ImGui::CalcItemWidth() - (buttonSize + style.ItemInnerSpacing.x));
		// 	ImGui::SetNextItemWidth(itemWidth);
		//
		// 	const ImVec2 originalButtonTextAlign = ImGui::GetStyle().ButtonTextAlign;
		// 	{
		// 		ImGui::GetStyle().ButtonTextAlign = { 0.0f, 0.5f };
		// 		float width = ImGui::GetContentRegionAvail().x;
		// 		float itemHeight = 28.0f;
		//
		// 		std::string buttonText = "Null";
		//
		// 		if (Entity entity = context->TryGetEntityWithUUID(entityID))
		// 		{
		// 			buttonText = entity.GetComponent<TagComponent>().Tag;
		// 		}
		//
		// 		ImGui::Button(GenerateLabelID(buttonText), { width, itemHeight });
		// 	}
		// 	ImGui::GetStyle().ButtonTextAlign = originalButtonTextAlign;
		//
		// 	if (ImGui::BeginDragDropTarget())
		// 	{
		// 		if (const auto data = ImGui::AcceptDragDropPayload("scene_entity_hierarchy"))
		// 		{
		// 			entityID = *static_cast<UUID*>(data->Data);
		// 			receivedValidEntity = true;
		// 		}
		//
		// 		ImGui::EndDragDropTarget();
		// 	}
		//
		// 	if (receivedValidEntity)
		// 	{
		// 		array.Set<uint64_t>(index, entityID);
		// 	}
		//
		// 	const ImVec2 backupFramePadding = style.FramePadding;
		// 	style.FramePadding.x = style.FramePadding.y;
		// 	ImGui::SameLine(0, style.ItemInnerSpacing.x);
		//
		// 	if (ImGui::Button(GenerateLabelID("x"), ImVec2(buttonSize, buttonSize)))
		// 	{
		// 		elementToRemove = index;
		// 	}
		//
		// 	style.FramePadding = backupFramePadding;
		//
		// 	ImGui::PopItemWidth();
		// 	ImGui::NextColumn();
		//
		// 	return receivedValidEntity;
		// }

		// static bool DrawFieldArray(Ref<Scene> sceneContext, const std::string& fieldName, ManagedArray& array, UnmanagedType nativeType)
		// {
		// 	bool changed = false;
		// 	intptr_t elementToRemove = -1;
		//
		// 	std::string arrayID = fmt::format("{0}FieldArray", fieldName);
		// 	ImGui::PushID(arrayID.c_str());
		//
		// 	ShiftCursor(10.0f, 9.0f);
		// 	ImGui::Text(fieldName.c_str());
		// 	ImGui::NextColumn();
		// 	ImGui::NextColumn();
		//
		// 	uintptr_t length = array.Length();
		// 	uintptr_t tempLength = length;
		//
		// 	if (UI::PropertyInput("Length", tempLength, 1, 1, ImGuiInputTextFlags_EnterReturnsTrue))
		// 	{
		// 		array.Resize(tempLength);
		// 		length = tempLength;
		// 		changed = true;
		// 	}
		//
		// 	ShiftCursorY(5.0f);
		//
		// 	auto drawScalarElement = [&array, &elementToRemove, &arrayID](std::string_view indexString, uintptr_t index, ImGuiDataType dataType, void* data, int32_t components, const char* format)
		// 	{
		// 		ImGuiStyle& style = ImGui::GetStyle();
		//
		// 		ShiftCursor(10.0f, 9.0f);
		// 		ImGui::Text(indexString.data());
		// 		ImGui::NextColumn();
		// 		ShiftCursorY(4.0f);
		// 		ImGui::PushItemWidth(-1);
		//
		// 		const float buttonSize = ImGui::GetFrameHeight();
		// 		ImGui::SetNextItemWidth(ImMax(1.0f, ImGui::CalcItemWidth() - (buttonSize + style.ItemInnerSpacing.x)));
		//
		// 		size_t dataSize = ImGui::DataTypeGetInfo(dataType)->Size;
		// 		if (components > 1)
		// 		{
		// 			if (ImGui::DragScalarN(GenerateID(), dataType, data, components, 1.0f, nullptr, nullptr, format, 0))
		// 			{
		// 				array.Set(index, Utils::ValueWrapper(data, dataSize));
		// 			}
		// 		}
		// 		else
		// 		{
		// 			if (ImGui::DragScalar(GenerateID(), dataType, data, 1.0f, nullptr, nullptr, format, (ImGuiSliderFlags)0))
		// 			{
		// 				array.Set(index, Utils::ValueWrapper(data, dataSize));
		// 			}
		// 		}
		//
		// 		const ImVec2 backupFramePadding = style.FramePadding;
		// 		style.FramePadding.x = style.FramePadding.y;
		// 		ImGui::SameLine(0, style.ItemInnerSpacing.x);
		//
		// 		if (ImGui::Button(GenerateLabelID("x"), ImVec2(buttonSize, buttonSize)))
		// 		{
		// 			elementToRemove = index;
		// 		}
		//
		// 		style.FramePadding = backupFramePadding;
		//
		// 		if (!IsItemDisabled())
		// 		{
		// 			DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
		// 		}
		//
		// 		ImGui::PopItemWidth();
		// 		ImGui::NextColumn();
		// 		Draw::Underline();
		// 	};
		//
		// 	auto drawStringElement = [&array, &elementToRemove](std::string_view indexString, uintptr_t index, const std::string& data)
		// 	{
		// 		ImGuiStyle& style = ImGui::GetStyle();
		//
		// 		ShiftCursor(10.0f, 9.0f);
		// 		ImGui::Text(indexString.data());
		// 		ImGui::NextColumn();
		// 		ShiftCursorY(4.0f);
		// 		ImGui::PushItemWidth(-1);
		//
		// 		const float buttonSize = ImGui::GetFrameHeight();
		// 		ImGui::SetNextItemWidth(ImMax(1.0f, ImGui::CalcItemWidth() - (buttonSize + style.ItemInnerSpacing.x)));
		//
		// 		char buffer[256] = {};
		// 		memcpy(buffer, data.c_str(), data.length());
		//
		// 		if (ImGui::InputText(GenerateID(), buffer, 256))
		// 		{
		// 			array.Set<std::string>(index, buffer);
		// 		}
		//
		// 		const ImVec2 backupFramePadding = style.FramePadding;
		// 		style.FramePadding.x = style.FramePadding.y;
		// 		ImGui::SameLine(0, style.ItemInnerSpacing.x);
		//
		// 		if (ImGui::Button(GenerateLabelID("x"), ImVec2(buttonSize, buttonSize)))
		// 		{
		// 			elementToRemove = index;
		// 		}
		//
		// 		style.FramePadding = backupFramePadding;
		//
		// 		if (!IsItemDisabled())
		// 		{
		// 			DrawItemActivityOutline(2.0f, true, Colors::Theme::accent);
		// 		}
		//
		// 		ImGui::PopItemWidth();
		// 		ImGui::NextColumn();
		// 		Draw::Underline();
		// 	};
		//
		// 	for (uintptr_t i = 0; i < length; i++)
		// 	{
		// 		std::string idString = fmt::format("[{0}]{1}-{0}", i, arrayID);
		// 		std::string indexString = fmt::format("[{0}]", i);
		//
		// 		ImGui::PushID(idString.c_str());
		//
		// 		switch (nativeType)
		// 		{
		// 			case UnmanagedType::Bool:
		// 			{
		// 				bool value = array[i].GetOrDefault<bool>(false);
		// 				if (UI::Property(indexString.c_str(), value))
		// 				{
		// 					array.Set(i, value);
		// 					changed = true;
		// 				}
		// 				break;
		// 			}
		// 			case UnmanagedType::Int8:
		// 			{
		// 				int8_t value = array[i].GetOrDefault<int8_t>(0);
		// 				drawScalarElement(indexString, i, ImGuiDataType_S8, &value, 1, "%d");
		// 				break;
		// 			}
		// 			case UnmanagedType::Int16:
		// 			{
		// 				int16_t value = array[i].GetOrDefault<int16_t>(0);
		// 				drawScalarElement(indexString, i, ImGuiDataType_S16, &value, 1, "%d");
		// 				break;
		// 			}
		// 			case UnmanagedType::Int32:
		// 			{
		// 				int32_t value = array[i].GetOrDefault<int32_t>(0);
		// 				drawScalarElement(indexString, i, ImGuiDataType_S32, &value, 1, "%d");
		// 				break;
		// 			}
		// 			case UnmanagedType::Int64:
		// 			{
		// 				int64_t value = array[i].GetOrDefault<int64_t>(0);
		// 				drawScalarElement(indexString, i, ImGuiDataType_S64, &value, 1, "%d");
		// 				break;
		// 			}
		// 			case UnmanagedType::UInt8:
		// 			{
		// 				uint8_t value = array[i].GetOrDefault<uint8_t>(0);
		// 				drawScalarElement(indexString, i, ImGuiDataType_U8, &value, 1, "%d");
		// 				break;
		// 			}
		// 			case UnmanagedType::UInt16:
		// 			{
		// 				uint16_t value = array[i].GetOrDefault<uint16_t>(0);
		// 				drawScalarElement(indexString, i, ImGuiDataType_U16, &value, 1, "%d");
		// 				break;
		// 			}
		// 			case UnmanagedType::UInt32:
		// 			{
		// 				uint32_t value = array[i].GetOrDefault<uint32_t>(0);
		// 				drawScalarElement(indexString, i, ImGuiDataType_U32, &value, 1, "%d");
		// 				break;
		// 			}
		// 			case UnmanagedType::UInt64:
		// 			{
		// 				uint64_t value = array[i].GetOrDefault<uint64_t>(0);
		// 				drawScalarElement(indexString, i, ImGuiDataType_U64, &value, 1, "%d");
		// 				break;
		// 			}
		// 			case UnmanagedType::Float:
		// 			{
		// 				float value = array[i].GetOrDefault<float>(0.0f);
		// 				drawScalarElement(indexString, i, ImGuiDataType_Float, &value, 1, "%.3f");
		// 				break;
		// 			}
		// 			case UnmanagedType::Double:
		// 			{
		// 				double value = array[i].GetOrDefault<double>(0.0);
		// 				drawScalarElement(indexString, i, ImGuiDataType_Double, &value, 1, "%.6f");
		// 				break;
		// 			}
		// 			case UnmanagedType::String:
		// 			{
		// 				std::string value = array[i].GetOrDefault<std::string>("");
		// 				drawStringElement(indexString, i, value);
		// 				break;
		// 			}
		// 			case UnmanagedType::Vector2:
		// 			{
		// 				glm::vec2 value = array[i].GetOrDefault<glm::vec2>(glm::vec2(0.0f));
		// 				drawScalarElement(indexString, i, ImGuiDataType_Float, glm::value_ptr(value), 2, "%.3f");
		// 				break;
		// 			}
		// 			case UnmanagedType::Vector3:
		// 			{
		// 				glm::vec3 value = array[i].GetOrDefault<glm::vec3>(glm::vec3(0.0f));
		// 				drawScalarElement(indexString, i, ImGuiDataType_Float, glm::value_ptr(value), 3, "%.3f");
		// 				break;
		// 			}
		// 			case UnmanagedType::Vector4:
		// 			{
		// 				glm::vec4 value = array[i].GetOrDefault<glm::vec4>(glm::vec4(0.0f));
		// 				drawScalarElement(indexString, i, ImGuiDataType_Float, glm::value_ptr(value), 4, "%.3f");
		// 				break;
		// 			}
		// 			case UnmanagedType::Entity:
		// 			{
		// 				UUID uuid = array[i].GetOrDefault<UUID>(0);
		// 				PropertyEntityReferenceArray(indexString.c_str(), uuid, sceneContext, array, i, elementToRemove);
		// 				break;
		// 			}
		// 			case UnmanagedType::Mesh:
		// 			{
		// 				AssetHandle handle = array[i].GetOrDefault<AssetHandle>(0);
		// 				PropertyAssetReferenceArray<Mesh>(indexString.c_str(), handle, array, i, elementToRemove);
		// 				break;
		// 			}
		// 			case UnmanagedType::StaticMesh:
		// 			{
		// 				AssetHandle handle = array[i].GetOrDefault<AssetHandle>(0);
		// 				PropertyAssetReferenceArray<StaticMesh>(indexString.c_str(), handle, array, i, elementToRemove);
		// 				break;
		// 			}
		// 			case UnmanagedType::Material:
		// 			{
		// 				AssetHandle handle = array[i].GetOrDefault<AssetHandle>(0);
		// 				PropertyAssetReferenceArray<MaterialAsset>(indexString.c_str(), handle, array, i, elementToRemove);
		// 				break;
		// 			}
		// 			case UnmanagedType::PhysicsMaterial:
		// 			{
		// 				AssetHandle handle = array[i].GetOrDefault<AssetHandle>(0);
		// 				PropertyAssetReferenceArray<PhysicsMaterial>(indexString.c_str(), handle, array, i, elementToRemove);
		// 				break;
		// 			}
		// 		}
		//
		// 		ImGui::PopID();
		// 	}
		//
		// 	ImGui::PopID();
		//
		// 	if (elementToRemove != -1)
		// 	{
		// 		array.RemoveAt(elementToRemove);
		// 		changed = true;
		// 	}
		//
		// 	return changed;
		// }

	}
}
