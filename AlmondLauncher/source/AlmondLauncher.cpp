#include "Almond.h"
#include "Almond/Core/EntryPoint.h"
#include "Almond/Utils/FileSystem.h"

#include "LauncherLayer.h"

#include <ShlObj.h>

#include "Almond/Library/UserPreferences.h"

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
			// Persistent Storage
			{
				PWSTR roamingFilePath;
				const HRESULT result = SHGetKnownFolderPath(FOLDERID_RoamingAppData, KF_FLAG_DEFAULT, nullptr, &roamingFilePath);
				AL_CORE_ASSERT(result == S_OK);
				std::wstring filepath = roamingFilePath;
				std::ranges::replace(filepath, L'\\', L'/');
				m_PersistentStoragePath = filepath + L"/AlmondLibrary";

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
		void OnLibraryOpened(const std::string& projectPath)
		{
			std::string almondDir = FileSystem::GetEnvironmentVariable("ALMOND_DIR");
			std::ranges::replace(almondDir, '\\', '/');

			const std::string almondLibraryWorkingDirectory = almondDir + "/AlmondLibrary";

#ifdef AL_DEBUG
			almondDir += "bin/Debug-windows-x86_64/AlmondLibrary";
#else
			almondDir += "bin/Release-windows-x86_64/AlmondLibrary";
#endif

			const std::string almondLibraryExe = almondDir + "/AlmondLibrary.exe";
			std::string commandLine = almondLibraryExe + " " + projectPath;

			PROCESS_INFORMATION processInfo;
			STARTUPINFOA startupInfo;
			ZeroMemory(&startupInfo, sizeof(STARTUPINFOA));
			startupInfo.cb = sizeof(startupInfo);

			if (CreateProcessA(almondLibraryExe.c_str(), commandLine.data(),
				nullptr, nullptr, FALSE,
				DETACHED_PROCESS, nullptr, almondLibraryWorkingDirectory.c_str(),
				&startupInfo, &processInfo))
			{
				CloseHandle(processInfo.hThread);
				CloseHandle(processInfo.hProcess);
			}
		}

	private:
		std::filesystem::path m_PersistentStoragePath;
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
