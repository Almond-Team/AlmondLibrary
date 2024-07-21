#pragma once

#include <map>
#include <string>
#include <filesystem>

namespace Almond
{
    class ApplicationSettings
    {
    public:
        ApplicationSettings(std::filesystem::path filepath);

        void Serialize();
        bool Deserialize();

        [[nodiscard]] bool HasKey(std::string_view key) const;

        [[nodiscard]] std::string Get(std::string_view name, const std::string& defaultValue = "") const;
        [[nodiscard]] float GetFloat(std::string_view name, float defaultValue = 0.0f) const;
        [[nodiscard]] int GetInt(std::string_view name, int defaultValue = 0) const;

        void Set(std::string_view name, std::string_view value);
        void SetFloat(std::string_view name, float value);
        void SetInt(std::string_view name, int value);

    private:
        std::filesystem::path m_FilePath;
        std::map<std::string, std::string> m_Settings;
    };
}
