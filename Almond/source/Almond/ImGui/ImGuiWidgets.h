#pragma once

struct ImVec2;
typedef void* ImTextureID;

namespace ImGui
{
	bool ImageTreeNode(const char* label, ImTextureID image);
}

template<typename T>
ImVec2 operator*(const ImVec2& v, T scalar);
