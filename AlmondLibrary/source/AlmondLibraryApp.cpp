#include <Almond.h>
#include <Almond/Core/EntryPoint.h>

#include "LibraryLayer.h"

#ifdef AL_PLATFORM_WINDOWS
	#include <Shlobj.h>
#endif

namespace Almond {

	class AlmondLibrary : public Application
	{
	public:
		AlmondLibrary(const ApplicationSpecification& specification, std::string_view libraryPath)
			: Application(specification), m_LibraryPath(libraryPath), m_UserPreferences(Ref<UserPreferences>::Create())
		{
		}

		virtual void OnInit() override
		{
			// Persistent Storage
			{
				m_PersistentStoragePath = Almond::FileSystem::GetPersistentStoragePath() / "AlmondLibrary";

				if (!std::filesystem::exists(m_PersistentStoragePath))
				{
					std::filesystem::create_directory(m_PersistentStoragePath);
				}
			}

			// User Preferences
			{
				UserPreferencesSerializer serializer(m_UserPreferences);
				if (!std::filesystem::exists(m_PersistentStoragePath / "UserPreferences.yaml"))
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
				m_UserPreferences->StartupLibrary = "D:/Programming/C++/AlmondLibrary/TestLibraries/NewLibrary/NewLibrary.allib";
				m_LibraryPath = "D:/Programming/C++/AlmondLibrary/TestLibraries/NewLibrary/NewLibrary.allib";
			}

			// Update the ALMOND_DIR environment variable every time we launch
			{
				std::filesystem::path workingDirectory = std::filesystem::current_path();

				if (workingDirectory.stem().string() == "AlmondLibrary")
				{
					workingDirectory = workingDirectory.parent_path();
				}

				FileSystem::SetEnvironmentVariable("ALMOND_DIR", workingDirectory.string());
			}

			PushLayer(new LibraryLayer(m_UserPreferences));
		}

	private:
		std::string m_LibraryPath;
		std::filesystem::path m_PersistentStoragePath;
		Ref<UserPreferences> m_UserPreferences;
	};

	Application* CreateApplication(int argc, char** argv)
	{
		std::string_view libraryPath;
		if (argc > 1)
		{
			libraryPath = argv[1];
		}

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
}