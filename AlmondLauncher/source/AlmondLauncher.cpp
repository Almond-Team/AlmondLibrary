#include <Almond/Core/EntryPoint.h>
#include "LauncherLayer.h"
#include <Almond/Utils/ProcessHelper.h>
#include "Almond/Utils/FileSystem.h"

namespace Almond
{
	class AlmondLauncherApplication : public Application
	{
	public:
		AlmondLauncherApplication(const ApplicationSpecification& specification)
			: Application(specification), m_UserPreferences(Ref<UserPreferences>::Create())
		{
		}

		virtual void OnInit() override
		{
			const std::filesystem::path persistentStoragePath = FileSystem::GetPersistentStoragePath();

			// User Preferences
			{
				UserPreferencesSerializer serializer(m_UserPreferences);
				if (!std::filesystem::exists(persistentStoragePath / "UserPreferences.yaml"))
				{
					serializer.Serialize(persistentStoragePath / "UserPreferences.yaml");
				}
				else
				{
					serializer.Deserialize(persistentStoragePath / "UserPreferences.yaml");
				}
			}

			LauncherProperties launcherProperties;
			launcherProperties.UserPreferences = m_UserPreferences;
			launcherProperties.LibraryOpenedCallback = std::bind(&AlmondLauncherApplication::OnLibraryOpened, this, std::placeholders::_1);

			// Installation Path
			{
				if (FileSystem::HasEnvironmentVariable("ALMOND_DIR"))
				{
					launcherProperties.InstallPath = FileSystem::GetEnvironmentVariable("ALMOND_DIR");
				}
			}

			SetShowStats(false);
			PushLayer(new LauncherLayer(launcherProperties));
		}

	private:
		void OnLibraryOpened(const std::string& libraryPath)
		{
			const std::filesystem::path almondDir = Almond::FileSystem::GetEnvironmentVariable("ALMOND_DIR");
			Almond::ProcessInfo almondlibraryProcessInfo;

#ifdef AL_DEBUG
	#define AL_BINDIR_PREFIX "Debug"
#else
	#define AL_BINDIR_PREFIX "Release"
#endif

#ifdef AL_PLATFORM_WINDOWS
	#define AL_BINDIR_PLATFORM "windows"
	#define AL_BIN_SUFFIX ".exe"
#elif defined(AL_PLATFORM_LINUX)
	#define AL_BINDIR_PLATFORM "linux"
#	define AL_BIN_SUFFIX ""
#endif

			almondlibraryProcessInfo.FilePath = almondDir / "bin" / AL_BINDIR_PREFIX "-" AL_BINDIR_PLATFORM "-x86_64" / "Hazelnut" / "Hazelnut" AL_BIN_SUFFIX;

			almondlibraryProcessInfo.CommandLine = libraryPath;
			almondlibraryProcessInfo.WorkingDirectory = almondDir / "Hazelnut";
			almondlibraryProcessInfo.Detached = true;
			ProcessHelper::CreateProcess(almondlibraryProcessInfo);
		}

	private:
		Ref<UserPreferences> m_UserPreferences;
	};

	Application* CreateApplication(int argc, char** argv)
	{
		ApplicationSpecification specification;
		specification.Name = "Almond Launcher";
		specification.WindowWidth = 1280;
		specification.WindowHeight = 720;
		specification.VSync = true;
		specification.StartMaximized = false;
		specification.Resizable = false;
		specification.WorkingDirectory = FileSystem::HasEnvironmentVariable("ALMOND_DIR") ? FileSystem::GetEnvironmentVariable("ALMOND_DIR") + "/AlmondLibrary" : "../AlmondLibrary";

		return new AlmondLauncherApplication(specification);
	}
}
