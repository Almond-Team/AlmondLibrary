#pragma once

namespace Almond
{
	class SettingsPanel
	{
	public:
		SettingsPanel() = default;

		void SetExternalPrograms(std::unordered_map<std::string, std::filesystem::path> programs) { m_ExternalPrograms = std::move(programs); }
		void AddExternalProgram(const std::string& name, const std::filesystem::path& path) { m_ExternalPrograms.emplace(name, path); }
		void AddExternalPrograms(const std::unordered_map<std::string, std::filesystem::path>& programs);

		void SetAssetsDirectory();

		void ToggleSettingsOpen();

		void OnImGuiRender();

	private:
		void SerializeSettings();
		void DeserializeSettings();

	private:
		bool m_IsSettingsOpen = false;
		std::unordered_map<std::string, std::filesystem::path> m_ExternalPrograms;
	};
}

