#include "alpch.h"
#include "UserPreferences.h"

#include "yaml-cpp/yaml.h"

#include <fstream>
#include <ranges>
#include <sstream>

namespace Almond
{
    UserPreferencesSerializer::UserPreferencesSerializer(const Ref<UserPreferences>& preferences)
        : m_Preferences(preferences)
    {
    }

    UserPreferencesSerializer::~UserPreferencesSerializer()
    {
    }

    void UserPreferencesSerializer::Serialize(const std::filesystem::path& filepath)
    {
        YAML::Emitter out;
        out << YAML::BeginMap;
        out << YAML::Key << "UserPrefs" << YAML::Value;
        {
            out << YAML::BeginMap;
            out << YAML::Key << "ShowWelcomeScreen" << YAML::Value << m_Preferences->ShowWelcomeScreen;

            if (!m_Preferences->StartupLibrary.empty())
                out << YAML::Key << "StartupLibrary" << YAML::Value << m_Preferences->StartupLibrary;

            {
                out << YAML::Key << "RecentLibraries";
                out << YAML::Value << YAML::BeginSeq;
                for (const auto& LibraryConfig : m_Preferences->RecentLibraries | std::views::values)
                {
                    out << YAML::BeginMap;
                    out << YAML::Key << "Name" << YAML::Value << LibraryConfig.Name;
                    out << YAML::Key << "LibraryPath" << YAML::Value << LibraryConfig.FilePath;
                    out << YAML::Key << "LastOpened" << YAML::Value << LibraryConfig.LastOpened;
                    out << YAML::EndMap;
                }
                out << YAML::EndSeq;
            }

            out << YAML::EndMap;
        }
        out << YAML::EndMap;

        std::ofstream fout(filepath);
        fout << out.c_str();

        m_Preferences->FilePath = filepath.string();
    }

    void UserPreferencesSerializer::Deserialize(const std::filesystem::path& filepath)
    {
        std::ifstream stream(filepath);
        AL_CORE_ASSERT(stream);
        std::stringstream strStream;
        strStream << stream.rdbuf();

        YAML::Node data = YAML::Load(strStream.str());
        if (!data["UserPrefs"])
            return;

        YAML::Node rootNode = data["UserPrefs"];
        m_Preferences->ShowWelcomeScreen = rootNode["ShowWelcomeScreen"].as<bool>();
        m_Preferences->StartupLibrary = rootNode["StartupLibrary"] ? rootNode["StartupLibrary"].as<std::string>() : "";

        for (auto recentLibrary : rootNode["RecentLibraries"])
        {
            RecentLibrary entry;
            entry.Name = recentLibrary["Name"].as<std::string>();
            entry.FilePath = recentLibrary["LibraryPath"].as<std::string>();
            entry.LastOpened = recentLibrary["LastOpened"] ? recentLibrary["LastOpened"].as<time_t>() : time(nullptr);
            m_Preferences->RecentLibraries[entry.LastOpened] = entry;
        }

        stream.close();

        m_Preferences->FilePath = filepath.string();
    }
}
