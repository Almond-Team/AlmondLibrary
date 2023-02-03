#pragma once

#include <map>

namespace Almond
{
    struct RecentLibrary
    {
        std::string Name;
        std::string FilePath;
<<<<<<< HEAD
        time_t LastOpened{};
=======
        time_t LastOpened;
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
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
