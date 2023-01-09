#include "alpch.h"
#include "ImGuiWidgets.h"

#include <imgui.h>
#include <imgui_internal.h>

namespace ImGui
{
	bool ImageTreeNode(const char* label, ImTextureID image)
	{
		ImGuiIO& io = ImGui::GetIO();
		ImGuiWindow* window = ImGui::GetCurrentWindow();

		const ImU32 id = window->GetID(label);
		const ImVec2 pos = window->DC.CursorPos;
		const ImRect bb(pos, ImVec2(pos.x + ImGui::GetContentRegionAvail().x, pos.y + ImGui::GetFontSize() + ImGui::GetStyle().FramePadding.y * 2));
		const bool opened = ImGui::TreeNodeBehaviorIsOpen(id);
		bool hovered, held;
		if (ImGui::ButtonBehavior(bb, id, &hovered, &held, true))
		{
			window->DC.StateStorage->SetInt(id, opened ? 0 : 1);
		}

		if (hovered || held)
		{
			window->DrawList->AddRectFilled(bb.Min, bb.Max, ImColor(ImGui::GetStyle().Colors[held ? ImGuiCol_ButtonActive : ImGuiCol_ButtonHovered]));
		}

		// TODO: Add arrow or switch image color by open parameter
		// Icon, text
		const auto text_col = ImGui::GetColorU32(ImGuiCol_Text);
		const float button_sz = ImGui::GetFontSize() + ImGui::GetStyle().FramePadding.y * 2;
		window->DrawList->AddImage(image, ImVec2(pos.x + button_sz, pos.y), ImVec2(pos.x + button_sz * 2, pos.y + button_sz), {0,1}, {1,0}, !opened ? ImColor(0.5f, 0.5f, 0.5f) : ImColor(1.0f, 1.0f, 1.0f));
		RenderArrow(window->DrawList, ImVec2(pos.x, pos.y + ImGui::GetStyle().FramePadding.y), text_col, opened ? ImGuiDir_Down : ImGuiDir_Right, 1.0f);
		ImGui::RenderText(ImVec2(pos.x + button_sz * 2 + ImGui::GetStyle().ItemInnerSpacing.x, pos.y + ImGui::GetStyle().FramePadding.y), label);

		ImGui::ItemSize(bb, ImGui::GetStyle().FramePadding.y);
		ImGui::ItemAdd(bb, id);

		if (opened)
		{
			ImGui::TreePush(label);
		}

		return opened;
	}
}

template<typename T>
ImVec2 operator*(const ImVec2& v, T scalar)
{
	return { v.x * scalar, v.y * scalar };
}
