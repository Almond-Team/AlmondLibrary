#pragma once

#include <map>

namespace Almond
{
    struct RecentLibrary
    {
        std::string Name;
        std::string FilePath;
        time_t LastOpened{};
    };

    struct UserPreferences : RefCounted
    {
        bool ShowWelcomeScreen = true;
        std::string StartupLibrary;
        std::map<time_t, RecentLibrary, std::greater<>> RecentLibraries;

        // Not Serialized
        std::string FilePath;
    };

    class UserPreferencesSerializer
    {
    public:
        UserPreferencesSerializer(const Ref<UserPreferences>& preferences);
        ~UserPreferencesSerializer() = default;

        void Serialize(const std::filesystem::path& filepath);
        void Deserialize(const std::filesystem::path& filepath);

    private:
        Ref<UserPreferences> m_Preferences;
    };
}
