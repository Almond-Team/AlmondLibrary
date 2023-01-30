#include "alpch.h"
#include "ImGuiFonts.h"

namespace Almond::UI {

	static std::unordered_map<std::string, ImFont*> s_Fonts;

	void Fonts::Add(const std::string& fontName, const std::string& filepath, float fontSize, bool isDefault)
	{
		if (s_Fonts.contains(fontName))
		{
			AL_CORE_WARN_TAG("EditorUI", "Tried to add font with name '{0}' but that name is already taken!", fontName);
			return;
		}

		auto& io = ImGui::GetIO();
		ImFont* font = io.Fonts->AddFontFromFileTTF(filepath.c_str(), fontSize, nullptr, io.Fonts->GetGlyphRangesCyrillic());
		AL_CORE_VERIFY(font, "Failed to load font file!");
		s_Fonts[fontName] = font;

		if (isDefault)
		{
			io.FontDefault = font;
		}
	}

	ImFont* Fonts::Get(const std::string& fontName)
	{
		AL_CORE_VERIFY(s_Fonts.contains(fontName), "Failed to find font with that name!");
		return s_Fonts[fontName];
	}

}
