#include "alpch.h"
#include "ApplicationSettings.h"
#include "Almond/Utils/FileSystem.h"

#include <yaml-cpp/yaml.h>

#include <sstream>
#include <filesystem>

namespace Almond
{
	static std::filesystem::path s_EditorSettingsPath;
	
	ApplicationSettings& ApplicationSettings::Get()
	{
		static ApplicationSettings s_Settings;
		return s_Settings;
	}

	void ApplicationSettingsSerializer::Init()
	{
		s_EditorSettingsPath = std::filesystem::absolute("Config");

		if (!FileSystem::Exists(s_EditorSettingsPath))
		{
			FileSystem::CreateDirectory(s_EditorSettingsPath);
		}
		s_EditorSettingsPath /= "ApplicationSettings.yaml";

		LoadSettings();
	}

#define AL_ENTER_GROUP(name) currentGroup = rootNode[name];
#define AL_READ_VALUE(name, type, var, defaultValue) var = currentGroup[name].as<type>(defaultValue)

	void ApplicationSettingsSerializer::LoadSettings()
	{
		// Generate default settings file if one doesn't exist
		if (!FileSystem::Exists(s_EditorSettingsPath))
		{
			SaveSettings();
			return;
		}

		std::ifstream stream(s_EditorSettingsPath);
		AL_CORE_VERIFY(stream)
		std::stringstream ss;
		ss << stream.rdbuf();

		YAML::Node data = YAML::Load(ss.str());
		if (!data["ApplicationSettings"]) return;

		YAML::Node rootNode = data["ApplicationSettings"];
		YAML::Node currentGroup = rootNode;

		auto& settings = ApplicationSettings::Get();

		AL_ENTER_GROUP("Almond Library")
		{
			AL_READ_VALUE("AdvancedMode", bool, settings.AdvancedMode, false);
		}

		AL_ENTER_GROUP("ContentBrowser")
		{
			AL_READ_VALUE("ShowAssetTypes", bool, settings.ContentBrowserShowAssetTypes, true);
			AL_READ_VALUE("ThumbnailSize", int, settings.ContentBrowserThumbnailSize, 128);
		}

		stream.close();
	}

#define AL_BEGIN_GROUP(name)\
		out << YAML::Key << name << YAML::Value << YAML::BeginMap;
#define AL_END_GROUP() out << YAML::EndMap;

#define AL_SERIALIZE_VALUE(name, value) out << YAML::Key << name << YAML::Value << value;

	void ApplicationSettingsSerializer::SaveSettings()
	{
		const auto& settings = ApplicationSettings::Get();

		YAML::Emitter out;
		out << YAML::BeginMap;
		AL_BEGIN_GROUP("ApplicationSettings")
		{
			AL_BEGIN_GROUP("Almond Library")
			{
				AL_SERIALIZE_VALUE("AdvancedMode", settings.AdvancedMode)
			}
			AL_END_GROUP()

			AL_BEGIN_GROUP("ContentBrowser")
			{
				AL_SERIALIZE_VALUE("ShowAssetTypes", settings.ContentBrowserShowAssetTypes)
				AL_SERIALIZE_VALUE("ThumbnailSize", settings.ContentBrowserThumbnailSize)
			}
			AL_END_GROUP()
		}
		AL_END_GROUP()
		out << YAML::EndMap;

		std::ofstream fout(s_EditorSettingsPath);
		fout << out.c_str();
		fout.close();
	}
}
