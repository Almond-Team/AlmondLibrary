#include <Almond.h>
#include <Almond/Core/EntryPoint.h>

#include "LibraryLayer.h"

#include <Shlobj.h>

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

				if (!m_LibraryPath.empty())
				{
					m_UserPreferences->StartupLibrary = m_LibraryPath;
				}
				else if (!m_UserPreferences->StartupLibrary.empty())
				{
					m_LibraryPath = m_UserPreferences->StartupLibrary;
				}
			}

<<<<<<< HEAD
			auto* libraryLayer = new LibraryLayer(m_UserPreferences);
=======
			LibraryLayer* libraryLayer = new LibraryLayer(m_UserPreferences);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			PushLayer(libraryLayer);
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

		return new AlmondLibrary(specification, libraryPath);
	}
}