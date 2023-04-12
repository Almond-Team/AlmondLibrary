#include "alpch.h"
#include "UICore.h"

#include "ImGuiUtilities.h"

#include <imgui_internal.h>

namespace Almond::UI
{
	static int s_UIContextID = 0;
	static uint32_t s_Counter = 0;
	static char s_IDBuffer[16 + 2 + 1] = "##";
	static char s_LabelIDBuffer[1024 + 1];

	// template<typename T>
	// static void Table(const char* tableName, const char** columns, uint32_t columnCount, const ImVec2& size, T callback)
	// {
	// 	if (size.x <= 0.0f || size.y <= 0.0f) return;
	//
	// 	constexpr float edgeOffset = 4.0f;
	//
	// 	ScopedStyle cellPadding(ImGuiStyleVar_CellPadding, ImVec2(4.0f, 0.0f));
	// 	const ImColor backgroundColor = ImColor(Colors::Theme::background);
	// 	const ImColor colRowAlt = ColorWithMultipliedValue(backgroundColor, 1.2f);
	// 	ScopedColor rowColor(ImGuiCol_TableRowBg, backgroundColor);
	// 	ScopedColor rowAltColor(ImGuiCol_TableRowBgAlt, colRowAlt);
	// 	ScopedColor tableColor(ImGuiCol_ChildBg, backgroundColor);
	//
	// 	constexpr ImGuiTableFlags flags = ImGuiTableFlags_NoPadInnerX
	// 		| ImGuiTableFlags_Resizable
	// 		| ImGuiTableFlags_Reorderable
	// 		| ImGuiTableFlags_ScrollY
	// 		| ImGuiTableFlags_RowBg;
	//
	// 	if (!ImGui::BeginTable(tableName, columnCount, flags, size)) return;
	//
	// 	const float cursorX = ImGui::GetCursorScreenPos().x;
	//
	// 	for (uint32_t i = 0; i < columnCount; i++)
	// 	{
	// 		ImGui::TableSetupColumn(columns[i]);
	// 	}
	//
	// 	// Headers
	// 	{
	// 		const ImColor activeColor = ColorWithMultipliedValue(backgroundColor, 1.3f);
	// 		ScopedColorStack headerCol(ImGuiCol_HeaderHovered, activeColor, ImGuiCol_HeaderActive, activeColor);
	//
	// 		ImGui::TableSetupScrollFreeze(ImGui::TableGetColumnCount(), 1);
	// 		ImGui::TableNextRow(ImGuiTableRowFlags_Headers, 22.0f);
	//
	// 		for (uint32_t i = 0; i < columnCount; i++)
	// 		{
	// 			ImGui::TableSetColumnIndex(i);
	// 			const char* columnName = ImGui::TableGetColumnName(i);
	// 			ImGui::PushID(columnName);
	// 			ShiftCursor(edgeOffset * 3.0f, edgeOffset * 2.0f);
	// 			ImGui::TableHeader(columnName);
	// 			ShiftCursor(-edgeOffset * 3.0f, -edgeOffset * 2.0f);
	// 			ImGui::PopID();
	// 		}
	// 		ImGui::SetCursorScreenPos(ImVec2(cursorX, ImGui::GetCursorScreenPos().y));
	// 		Draw::Underline(true, 0.0f, 5.0f);
	// 	}
	//
	// 	callback();
	// 	ImGui::EndTable();
	// }

	const char* GenerateID()
	{
		snprintf(s_IDBuffer + 2, 16, "%u", s_Counter++);
		return s_IDBuffer;
	}

	const char* GenerateLabelID(std::string_view label)
	{
		*fmt::format_to_n(s_LabelIDBuffer, std::size(s_LabelIDBuffer), "{}##{}", label, s_Counter++).out = 0;
		return s_LabelIDBuffer;
	}

	void PushID()
	{
		ImGui::PushID(s_UIContextID++);
		s_Counter = 0;
	}

	void PopID()
	{
		ImGui::PopID();
		s_UIContextID--;
	}

	bool IsInputEnabled()
	{
		const auto& io = ImGui::GetIO();
		return (io.ConfigFlags & ImGuiConfigFlags_NoMouse) == 0 && (io.ConfigFlags & ImGuiConfigFlags_NavNoCaptureKeyboard) == 0;
	}

	void SetInputEnabled(bool enabled)
	{
		auto& io = ImGui::GetIO();

		if (enabled)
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

	void ShiftCursorX(float distance)
	{
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + distance);
	}

	void ShiftCursorY(float distance)
	{
		ImGui::SetCursorPosY(ImGui::GetCursorPosY() + distance);
	}

	void ShiftCursor(float x, float y)
	{
		const ImVec2 cursor = ImGui::GetCursorPos();
		ImGui::SetCursorPos(ImVec2(cursor.x + x, cursor.y + y));
	}

	void BeginPropertyGrid(uint32_t columns)
	{
		PushID();
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 4.0f));
		ImGui::Columns(columns);
	}

	void EndPropertyGrid()
	{
		ImGui::Columns(1);
		Draw::Underline();
		ImGui::PopStyleVar(2); // ItemSpacing, FramePadding
		ShiftCursorY(18.0f);
		PopID();
	}

	bool BeginTreeNode(const char* name, bool defaultOpen)
	{
		ImGuiTreeNodeFlags treeNodeFlags = ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_FramePadding;
		if (defaultOpen)
			treeNodeFlags |= ImGuiTreeNodeFlags_DefaultOpen;

		return ImGui::TreeNodeEx(name, treeNodeFlags);
	}

	void EndTreeNode()
	{
		ImGui::TreePop();
	}

	bool ColoredButton(const char* label, const ImVec4& backgroundColor, ImVec2 buttonSize)
	{
		ScopedColor buttonColor(ImGuiCol_Button, backgroundColor);
		return ImGui::Button(label, buttonSize);
	}

	bool ColoredButton(const char* label, const ImVec4& backgroundColor, const ImVec4& foregroundColor, ImVec2 buttonSize)
	{
		ScopedColor textColor(ImGuiCol_Text, foregroundColor);
		ScopedColor buttonColor(ImGuiCol_Button, backgroundColor);
		return ImGui::Button(label, buttonSize);
	}


	bool TableRowClickable(const char* id, float rowHeight)
	{
		ImGuiWindow* window = ImGui::GetCurrentWindow();
		window->DC.CurrLineSize.y = rowHeight;

		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();

		window->DC.CurrLineTextBaseOffset = 3.0f;
		const ImVec2 rowAreaMin = ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), 0).Min;
		const ImVec2 rowAreaMax = { ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), ImGui::TableGetColumnCount() - 1).Max.x, rowAreaMin.y + rowHeight };

		ImGui::PushClipRect(rowAreaMin, rowAreaMax, false);

		bool isRowHovered, held;
		const bool isRowClicked = ImGui::ButtonBehavior(ImRect(rowAreaMin, rowAreaMax), ImGui::GetID(id),
		                                                &isRowHovered, &held, ImGuiButtonFlags_AllowItemOverlap);

		ImGui::SetItemAllowOverlap();
		ImGui::PopClipRect();

		return isRowClicked;
	}

	void Separator(ImVec2 size, ImVec4 color)
	{
		ImGui::PushStyleColor(ImGuiCol_ChildBg, color);
		ImGui::BeginChild("sep", size);
		ImGui::EndChild();
		ImGui::PopStyleColor();
	}

	bool IsWindowFocused(const char* windowName, const bool checkRootWindow)
	{
		const ImGuiWindow* currentNavWindow = GImGui->NavWindow;

		if (checkRootWindow)
		{
			// Get the actual nav window (not e.g a table)
			const ImGuiWindow* lastWindow = nullptr;
			while (lastWindow != currentNavWindow)
			{
				lastWindow = currentNavWindow;
				currentNavWindow = currentNavWindow->RootWindow;
			}
		}

		return currentNavWindow == ImGui::FindWindowByName(windowName);
	}

	void HelpMarker(const char* desc)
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

	bool ImageButton(const Ref<Texture2D>& texture, const ImVec2& size, const ImVec4& tint)
	{
		return ImageButton(texture, size, ImVec2(0, 0), ImVec2(1, 1), -1, ImVec4(0, 0, 0, 0), tint);
	}

}
