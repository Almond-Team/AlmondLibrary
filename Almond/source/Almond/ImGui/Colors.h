#pragma once
#include <imgui.h>

namespace Colors
{
	static float Convert_sRGB_FromLinear(float linearValue);
	static float Convert_sRGB_ToLinear(float sRGBValue);
	ImVec4 ConvertFromSRGB(ImVec4 color);
	ImVec4 ConvertToSRGB(ImVec4 color);

	// To experiment with editor theme live you can change these constexpr into static
	// members of a static "Theme" class and add a quick ImGui window to adjust the colour values
	namespace Theme
	{
<<<<<<< HEAD
		constexpr ImU32 accent = IM_COL32(236, 158, 36, 255);
		constexpr ImU32 highlight = IM_COL32(39, 185, 242, 255);
		constexpr ImU32 niceBlue = IM_COL32(83, 232, 254, 255);
		constexpr ImU32 compliment = IM_COL32(78, 151, 166, 255);
		constexpr ImU32 background = IM_COL32(36, 36, 36, 255);
		constexpr ImU32 backgroundDark = IM_COL32(26, 26, 26, 255);
		constexpr ImU32 titlebar = IM_COL32(21, 21, 21, 255);
		constexpr ImU32 propertyField = IM_COL32(15, 15, 15, 255);
		constexpr ImU32 text = IM_COL32(192, 192, 192, 255);
		constexpr ImU32 textBrighter = IM_COL32(210, 210, 210, 255);
		constexpr ImU32 textDarker = IM_COL32(128, 128, 128, 255);
		constexpr ImU32 muted = IM_COL32(77, 77, 77, 255);
		constexpr ImU32 groupHeader =	IM_COL32(47, 47, 47, 255);
		//constexpr auto selection				= IM_COL32(191, 177, 155, 255);
		//constexpr auto selectionMuted			= IM_COL32(59, 57, 45, 255);
		constexpr ImU32 selection =		IM_COL32(237, 192, 119, 255);
		constexpr ImU32 selectionMuted = IM_COL32(237, 201, 142, 23);

		//constexpr auto backgroundPopup =		IM_COL32(63, 73, 77, 255); // in between
		//constexpr auto backgroundPopup =		IM_COL32(63, 77, 76, 255); // most green
		constexpr ImU32 backgroundPopup = IM_COL32(50, 50, 50, 255); // most blue
=======
		constexpr auto accent =			IM_COL32(236, 158, 36, 255);
		constexpr auto highlight =		IM_COL32(39, 185, 242, 255);
		constexpr auto niceBlue =		IM_COL32(83, 232, 254, 255);
		constexpr auto compliment =		IM_COL32(78, 151, 166, 255);
		constexpr auto background =		IM_COL32(36, 36, 36, 255);
		constexpr auto backgroundDark = IM_COL32(26, 26, 26, 255);
		constexpr auto titlebar =		IM_COL32(21, 21, 21, 255);
		constexpr auto propertyField =	IM_COL32(15, 15, 15, 255);
		constexpr auto text =			IM_COL32(192, 192, 192, 255);
		constexpr auto textBrighter =	IM_COL32(210, 210, 210, 255);
		constexpr auto textDarker =		IM_COL32(128, 128, 128, 255);
		constexpr auto muted =			IM_COL32(77, 77, 77, 255);
		constexpr auto groupHeader =	IM_COL32(47, 47, 47, 255);
		//constexpr auto selection				= IM_COL32(191, 177, 155, 255);
		//constexpr auto selectionMuted			= IM_COL32(59, 57, 45, 255);
		constexpr auto selection =		IM_COL32(237, 192, 119, 255);
		constexpr auto selectionMuted = IM_COL32(237, 201, 142, 23);

		//constexpr auto backgroundPopup =		IM_COL32(63, 73, 77, 255); // in between
		//constexpr auto backgroundPopup =		IM_COL32(63, 77, 76, 255); // most green
		constexpr auto backgroundPopup = IM_COL32(50, 50, 50, 255); // most blue
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	}
}
