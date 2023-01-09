#include "alpch.h"
#include "SettingsPanel.h"

#include "Almond/Utils/YamlSerialization/Serializer.h"
#include "Almond/Utils/PlatformUtils.h"
#include "TreeContentBrowserPanel.h"

#include <imgui/imgui.h>

using namespace Almond;

void SettingsPanel::AddExternalPrograms(const std::unordered_map<std::string, std::filesystem::path>& programs)
{
	for (auto& [name, path] : programs)
	{
		m_ExternalPrograms.emplace(name, path);
	}
}

void SettingsPanel::SetAssetsDirectory()
{
	std::string path;
	if (FileDialogs::SelectFolder(path))
	{
		TreeContentBrowserPanel::SetAssetsPath(path);
	}
}

void SettingsPanel::ToggleSettingsOpen()
{
	m_IsSettingsOpen = !m_IsSettingsOpen;

	if (m_IsSettingsOpen)
	{
		DeserializeSettings();
	}
}

void SettingsPanel::OnImGuiRender()
{
	if (m_IsSettingsOpen)
	{
		ImGui::Begin("Preferences");

		for (auto& [name, path] : m_ExternalPrograms)
		{
			const auto text = name + " " + "path";
			ImGui::TextWrapped(text.c_str());

			const auto label = "##" + name;
			static char buf1[64] = "";
			strcpy_s(buf1, path.string().c_str());
			if (ImGui::InputText(label.c_str(), buf1, 64, ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue))
			{
				path = buf1;
				SerializeSettings();
			}
		}

		if (ImGui::Button("Set assets folder"))
		{
			SetAssetsDirectory();
		}

		ImGui::End();
	}
}

void SettingsPanel::SerializeSettings()
{
	Serializer::Serialize<std::string, std::filesystem::path>(m_ExternalPrograms,"D:/Programming/C++/AlmondLibrary/AlmondLibrary/Resources/Settings/Settings.yaml");
}

void SettingsPanel::DeserializeSettings()
{
	Serializer::Deserialize<std::string, std::filesystem::path>(m_ExternalPrograms, "D:/Programming/C++/AlmondLibrary/AlmondLibrary/Resources/Settings/Settings.yaml");
}
