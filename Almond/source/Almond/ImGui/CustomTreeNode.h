#pragma once

#include "Almond/Core/Ref.h"

#include <imgui/imgui.h>

namespace Almond
{
    class Texture2D;
}

namespace ImGui
{
    bool ImageTreeNode(const char* label, ImTextureID image);

    bool TreeNodeWithIcon(Almond::Ref<Almond::Texture2D> icon, ImGuiID id, ImGuiTreeNodeFlags flags, const char* label,
                          const char* label_end, ImColor iconTint = IM_COL32_WHITE);
    bool TreeNodeWithIcon(Almond::Ref<Almond::Texture2D> icon, const void* ptr_id, ImGuiTreeNodeFlags flags,
                          ImColor iconTint, const char* fmt, ...);
    bool TreeNodeWithIcon(const Almond::Ref<Almond::Texture2D>& icon, const char* label, ImGuiTreeNodeFlags flags,
                          ImColor iconTint = IM_COL32_WHITE);
} // namespace UI
