#include "alpch.h"
#include "SettingsPanel.h"

#include "Almond/Utils/FileSystem.h"
#include "TreeContentBrowserPanel.h"

#include "Almond/Editor/ApplicationSettings.h"
#include "Almond/Editor/EditorResources.h"

#include "Almond/ImGui/ImGui.h"

#include "Almond/Asset/AssetManager.h"
#include "Almond/Core/Input.h"
#include "Almond/Renderer/Renderer.h"

#include "Almond/Audio/AudioEngine.h"

namespace Almond
{
	SettingsPanel::SettingsPanel()
	{
		m_Pages.push_back({ "Renderer", [this]() { DrawRendererPage(); } });
		m_Pages.push_back({ "Almond Library", [this](){ DrawAlmondLibraryPage(); }});
		m_Pages.push_back({ "Scripting", [this](){ DrawScriptingPage(); }});
		m_Pages.push_back({ "External Programs", [this]() { DrawExternalProgramsPage(); } });
	}

	SettingsPanel::~SettingsPanel()
	{
		m_Pages.clear();
	}

	void SettingsPanel::SetExternalPrograms(std::unordered_map<std::string, std::filesystem::path> programs)
	{
		auto& editorSettings = ApplicationSettings::Get();
		editorSettings.ExternalPrograms = std::move(programs);
		ApplicationSettingsSerializer::SaveSettings();
	}

	void SettingsPanel::AddExternalProgram(std::string name, std::filesystem::path path)
	{
		auto& editorSettings = ApplicationSettings::Get();
		editorSettings.ExternalPrograms.emplace(name, path);
		ApplicationSettingsSerializer::SaveSettings();
	}

	void SettingsPanel::AddExternalPrograms(const std::unordered_map<std::string, std::filesystem::path>& programs)
	{
		auto& editorSettings = ApplicationSettings::Get();
		for (auto& [name, path] : programs)
		{
			editorSettings.ExternalPrograms.emplace(name, path);
		}
		ApplicationSettingsSerializer::SaveSettings();
	}

	void SettingsPanel::OnImGuiRender(bool& isOpen)
	{
		if (!isOpen) return;

		if (ImGui::Begin("Application Settings", &isOpen))
		{
			UI::ScopedStyle spacing(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));
			UI::ScopedStyle padding(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 4.0f));

			constexpr ImGuiTableFlags tableFlags = ImGuiTableFlags_Resizable
				| ImGuiTableFlags_SizingFixedFit
				| ImGuiTableFlags_BordersInnerV;

			UI::PushID();
			if (ImGui::BeginTable("", 2, tableFlags, ImVec2(ImGui::GetContentRegionAvail().x,
				ImGui::GetContentRegionAvail().y - 8.0f)))
			{
				ImGui::TableSetupColumn("Page List", 0, 300.0f);
				ImGui::TableSetupColumn("Page Contents", ImGuiTableColumnFlags_WidthStretch);

				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				DrawPageList();

				ImGui::TableSetColumnIndex(1);
				if (m_CurrentPage < m_Pages.size())
				{
					ImGui::BeginChild("##page_contents", ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetWindowHeight()));
					m_Pages[m_CurrentPage].RenderFunction();
					ImGui::EndChild();
				}
				else
				{
					AL_CORE_ERROR_TAG("ApplicationSettingsPanel", "Invalid page selected!");
				}

				ImGui::EndTable();
			}
			UI::PopID();
		}
		ImGui::End();
	}

	void SettingsPanel::DrawPageList()
	{
		if (!ImGui::BeginChild("##page_list")) return;

		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
		ImGui::PushStyleColor(ImGuiCol_Header, IM_COL32_DISABLE);
		ImGui::PushStyleColor(ImGuiCol_HeaderActive, IM_COL32_DISABLE);
		ImGui::PushStyleColor(ImGuiCol_HeaderHovered, IM_COL32_DISABLE);

		for (uint32_t i = 0; i < m_Pages.size(); i++)
		{
			UI::ShiftCursorX(ImGuiStyleVar_WindowPadding);
			const auto& page = m_Pages[i];

			const char* label = UI::GenerateLabelID(page.Name);
			bool selected = i == m_CurrentPage;

			// ImGui item height hack
			auto* window = ImGui::GetCurrentWindow();
			window->DC.CurrLineSize.y = 20.0f;
			window->DC.CurrLineTextBaseOffset = 3.0f;
			//---------------------------------------------

			const ImRect itemRect = { window->WorkRect.Min.x, window->DC.CursorPos.y,
									  window->WorkRect.Max.x, window->DC.CursorPos.y + window->DC.CurrLineSize.y };

			const bool isItemClicked = [&itemRect, &label]
			{
				if (ImGui::ItemHoverable(itemRect, ImGui::GetID(label)))
				{
					return ImGui::IsMouseDown(ImGuiMouseButton_Left) || ImGui::IsMouseReleased(ImGuiMouseButton_Left);
				}
				return false;
			}();

			const bool isWindowFocused = ImGui::IsWindowFocused();


			auto fillWithColour = [&](const ImColor& colour)
			{
				const ImU32 bgColor = ImGui::ColorConvertFloat4ToU32(colour);
				ImGui::GetWindowDrawList()->AddRectFilled(itemRect.Min, itemRect.Max, bgColor);
			};

			ImGuiTreeNodeFlags flags = (selected ? ImGuiTreeNodeFlags_Selected : 0) | ImGuiTreeNodeFlags_SpanFullWidth;

			
			// Fill background
			//----------------
			if (selected || isItemClicked)
			{
				if (isWindowFocused)
				{
					fillWithColour(Colors::Theme::selection);
				}
				else
				{
					const ImColor col = UI::ColorWithMultipliedValue(Colors::Theme::selection, 0.8f);
					fillWithColour(UI::ColorWithMultipliedSaturation(col, 0.7f));
				}

				ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::backgroundDark);
			}
			else
			{
				ImGui::PushStyleColor(ImGuiCol_HeaderHovered, Colors::Theme::groupHeader);
			}

			if (ImGui::Selectable(label, &selected))
			{
				m_CurrentPage = i;
			}

			ImGui::PopStyleColor();

			UI::ShiftCursorY(3.0f);
		}

		ImGui::PopStyleColor(3);
		ImGui::PopStyleVar();

		// Draw side shadow
		const ImRect windowRect = UI::RectExpanded(ImGui::GetCurrentWindow()->Rect(), 0.0f, 10.0f);
		ImGui::PushClipRect(windowRect.Min, windowRect.Max, false);
		UI::DrawShadowInner(EditorResources::ShadowTexture, 20.0f, windowRect, 1.0f, windowRect.GetHeight() / 4.0f, false, true, false, false);
		ImGui::PopClipRect();

		ImGui::EndChild();
	}

	void SettingsPanel::DrawRendererPage()
	{
		auto& editorSettings = ApplicationSettings::Get();
		bool saveSettings = false;

		UI::BeginPropertyGrid();
		{
			ImGui::Text("Nothing here for now...");
		}
		UI::EndPropertyGrid();

		if (saveSettings)
		{
			ApplicationSettingsSerializer::SaveSettings();
		}
	}

	void SettingsPanel::DrawExternalProgramsPage()
	{
		auto& editorSettings = ApplicationSettings::Get();
		bool saveSettings = false;

		UI::BeginPropertyGrid();
		{
			for (auto& [name, path] : editorSettings.ExternalPrograms)
			{
				saveSettings |= UI::PropertyPath(name.c_str(), path);
				UI::SetTooltip(std::format("The path to the {} program. Requires restart if changed.", name));
			}
		}
		UI::EndPropertyGrid();

		if (saveSettings)
		{
			ApplicationSettingsSerializer::SaveSettings();
		}
	}

	void SettingsPanel::DrawScriptingPage()
	{
		auto& editorSettings = ApplicationSettings::Get();
		bool saveSettings = false;

		UI::BeginPropertyGrid();
		{
			saveSettings |= UI::Property("Show Hidden Fields", editorSettings.ShowHiddenFields);
			UI::SetTooltip("Determines if Script Components will display \"hidden\" fields, e.g fields that have been deleted, or are non-public.");
		}
		UI::EndPropertyGrid();

		if (saveSettings)
		{
			ApplicationSettingsSerializer::SaveSettings();
		}
	}

	void SettingsPanel::DrawAlmondLibraryPage()
	{
		auto& editorSettings = ApplicationSettings::Get();
		bool saveSettings = false;

		UI::BeginPropertyGrid();
		{
			saveSettings |= UI::Property("Advanced Mode", editorSettings.AdvancedMode);
			UI::SetTooltip("Shows hidden options in Almond Library which can be used to fix things.");
		}
		UI::EndPropertyGrid();

		if (saveSettings)
		{
			ApplicationSettingsSerializer::SaveSettings();
		}
	}
}
	