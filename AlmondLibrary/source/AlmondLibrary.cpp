#include <Almond.h>
#include <Almond/Utils/FileSystem.h>
#include <Almond/Utils/CommandLineParser.h>
#include <Almond/Core/EntryPoint.h>
#include "LibraryLayer.h"

#ifdef AL_PLATFORM_WINDOWS
#include <Shlobj.h>
#endif

class AlmondLibrary : public Almond::Application
{
public:
    AlmondLibrary(const Almond::ApplicationSpecification& specification, std::string_view libraryPath)
        : Application(specification), m_LibraryPath(libraryPath),
          m_UserPreferences(Almond::Ref<Almond::UserPreferences>::Create())
    {
        if (libraryPath.empty())
        {
            m_UserPreferences->StartupLibrary =
                "D:/Programming/C++/AlmondLibrary/TestLibraries/NewLibrary/NewLibrary.allib";
            m_LibraryPath = "D:/Programming/C++/AlmondLibrary/TestLibraries/NewLibrary/NewLibrary.allib";
        }
    }

    void OnInit() override
    {
        // Persistent Storage
        {
            m_PersistentStoragePath = Almond::FileSystem::GetPersistentStoragePath() / "AlmondLibrary";

            if (!exists(m_PersistentStoragePath))
            {
                create_directory(m_PersistentStoragePath);
            }
        }

        // User Preferences
        {
            Almond::UserPreferencesSerializer serializer(m_UserPreferences);
            if (!exists(m_PersistentStoragePath / "UserPreferences.yaml"))
            {
                serializer.Serialize(m_PersistentStoragePath / "UserPreferences.yaml");
            }
            else
            {
                serializer.Deserialize(m_PersistentStoragePath / "UserPreferences.yaml");
            }

            if (!m_LibraryPath.empty())
            {
                m_UserPreferences->StartupLibrary = m_LibraryPath;
            }
            else if (!m_UserPreferences->StartupLibrary.empty())
            {
                m_LibraryPath = m_UserPreferences->StartupLibrary;
            }
        }

        // Update the ALMOND_DIR environment variable every time we launch
        {
            auto workingDirectory = std::filesystem::current_path();

            if (workingDirectory.stem().string() == "AlmondLibrary")
            {
                workingDirectory = workingDirectory.parent_path();
            }

            Almond::FileSystem::SetEnvironmentVariable("ALMOND_DIR", workingDirectory.string());
        }

        PushLayer(new Almond::LibraryLayer(m_UserPreferences));
    }

private:
    std::string m_LibraryPath;
    std::filesystem::path m_PersistentStoragePath;
    Almond::Ref<Almond::UserPreferences> m_UserPreferences;
};

Almond::Application* Almond::CreateApplication(int argc, char** argv)
{
    CommandLineParser cli(argc, argv);

    auto raw = cli.GetRawArgs();
    if (raw.size() > 1)
    {
        AL_CORE_WARN("More than one project path specified, using `{}'", raw[0]);
    }

    auto cd = cli.GetOpt("C");
    if (!cd.empty())
    {
        FileSystem::SetWorkingDirectory(cd);
    }

    std::string_view libraryPath;
    if (!raw.empty()) libraryPath = raw[0];

    ApplicationSpecification specification;
    specification.Name = "Almond Library";
    specification.WindowWidth = 1600;
    specification.WindowHeight = 900;
    specification.StartMaximized = true;
    specification.VSync = true;
    //specification.RenderConfig.ShaderPackPath = "Resources/ShaderPack.hsp";

    specification.CoreThreadingPolicy = ThreadingPolicy::SingleThreaded;

    return new AlmondLibrary(specification, libraryPath);
}
