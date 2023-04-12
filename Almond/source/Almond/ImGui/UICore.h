#pragma once

#include "Almond/Renderer/Texture.h"
#include <imgui.h>

template<typename T>
ImVec2 operator*(const ImVec2& v, T scalar)
{
	return { v.x * scalar, v.y * scalar };
}

inline bool operator<(const ImVec2& lhs, const ImVec2& rhs)
{
	return lhs.x < rhs.x&& lhs.y < rhs.y;
}

namespace Almond::UI
{
	const char* GenerateID();
	const char* GenerateLabelID(std::string_view label);
	void PushID();
	void PopID();

	bool IsInputEnabled();
	void SetInputEnabled(bool enabled);

	void ShiftCursorX(float distance);
	void ShiftCursorY(float distance);
	void ShiftCursor(float x, float y);

	void BeginPropertyGrid(uint32_t columns = 2);
	void EndPropertyGrid();

	bool BeginTreeNode(const char* name, bool defaultOpen = true);
	void EndTreeNode();

	bool ColoredButton(const char* label, const ImVec4& backgroundColor, ImVec2 buttonSize = { 16.0f, 16.0f });
	bool ColoredButton(const char* label, const ImVec4& backgroundColor, const ImVec4& foregroundColor, ImVec2 buttonSize = { 16.0f, 16.0f });


	template<typename T>
	static void Table(const char* tableName, const char** columns, uint32_t columnCount, const ImVec2& size, T callback);

	bool TableRowClickable(const char* id, float rowHeight);
	void Separator(ImVec2 size, ImVec4 color);

	bool IsWindowFocused(const char* windowName, const bool checkRootWindow = true);
	void HelpMarker(const char* desc);

	//=========================================================================================
	/// Images / Textures (Requires e.g Vulkan Implementation)

	ImTextureID GetTextureID(Ref<Texture2D> texture);

	void Image(const Ref<Image2D>& image, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), const ImVec4& tint_col = ImVec4(1, 1, 1, 1), const ImVec4& border_col = ImVec4(0, 0, 0, 0));
	void Image(const Ref<Image2D>& image, uint32_t layer, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), const ImVec4& tint_col = ImVec4(1, 1, 1, 1), const ImVec4& border_col = ImVec4(0, 0, 0, 0));
	void ImageMip(const Ref<Image2D>& image, uint32_t mip, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), const ImVec4& tint_col = ImVec4(1, 1, 1, 1), const ImVec4& border_col = ImVec4(0, 0, 0, 0));
	void Image(const Ref<Texture2D>& texture, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), const ImVec4& tint_col = ImVec4(1, 1, 1, 1), const ImVec4& border_col = ImVec4(0, 0, 0, 0));
	bool ImageButton(const Ref<Image2D>& image, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), int frame_padding = -1, const ImVec4& bg_col = ImVec4(0, 0, 0, 0), const ImVec4& tint_col = ImVec4(1, 1, 1, 1));
	bool ImageButton(const char* stringID, const Ref<Image2D>& image, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), int frame_padding = -1, const ImVec4& bg_col = ImVec4(0, 0, 0, 0), const ImVec4& tint_col = ImVec4(1, 1, 1, 1));
	bool ImageButton(const Ref<Texture2D>& texture, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), int frame_padding = -1, const ImVec4& bg_col = ImVec4(0, 0, 0, 0), const ImVec4& tint_col = ImVec4(1, 1, 1, 1));
	bool ImageButton(const char* stringID, const Ref<Texture2D>& texture, const ImVec2& size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), int frame_padding = -1, const ImVec4& bg_col = ImVec4(0, 0, 0, 0), const ImVec4& tint_col = ImVec4(1, 1, 1, 1));

	bool ImageButton(const Ref<Texture2D>& texture, const ImVec2& size, const ImVec4& tint);

}
