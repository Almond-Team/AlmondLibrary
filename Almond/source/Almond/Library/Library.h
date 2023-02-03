#pragma once

#include "Almond/Core/Ref.h"
<<<<<<< HEAD
#include "Almond/Core/Logger/Assert.h"
#include "Almond/Core/Logger/Log.h"
=======
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

#include <filesystem>

namespace Almond
{
    struct LibraryConfig
    {
        std::string Name;

        std::string AssetDirectory;
        std::string AssetRegistryPath;

        std::string AudioCommandsRegistryPath = "Assets/AudioCommandsRegistry.alr";

        std::string MeshPath;
        std::string MeshSourcePath;

        std::string DefaultNamespace;

        std::string StartScene;
        
        bool EnableAutoSave = false;
        int AutoSaveIntervalSeconds = 300;

        // Not serialized
<<<<<<< HEAD
        std::string LibraryFileName;
=======
        std::string LibraryName;
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
        std::string LibraryDirectory;
    };
    
    class Library : public RefCounted
    {
    public:
        Library() = default;
        ~Library() = default;

        const LibraryConfig& GetConfig() const { return m_Config; }

		static Ref<Library> GetActive() { return s_ActiveLibrary; }
		static void SetActive(Ref<Library> project);

		static const std::string& GetLibraryName()
		{
			AL_CORE_ASSERT(s_ActiveLibrary);
			return s_ActiveLibrary->GetConfig().Name;
		}

		static std::filesystem::path GetLibraryDirectory()
		{
			AL_CORE_ASSERT(s_ActiveLibrary);
			return s_ActiveLibrary->GetConfig().LibraryDirectory;
		}

		static std::filesystem::path GetAssetDirectory()
		{
			AL_CORE_ASSERT(s_ActiveLibrary);
			return std::filesystem::path(s_ActiveLibrary->GetConfig().LibraryDirectory) / s_ActiveLibrary->GetConfig().AssetDirectory;
		}

		static std::filesystem::path GetAssetRegistryPath()
		{
			AL_CORE_ASSERT(s_ActiveLibrary);
			return std::filesystem::path(s_ActiveLibrary->GetConfig().LibraryDirectory) / s_ActiveLibrary->GetConfig().AssetRegistryPath;
		}

		static std::filesystem::path GetMeshPath()
		{
			AL_CORE_ASSERT(s_ActiveLibrary);
			return std::filesystem::path(s_ActiveLibrary->GetConfig().LibraryDirectory) / s_ActiveLibrary->GetConfig().MeshPath;
		}

		static std::filesystem::path GetAudioCommandsRegistryPath()
		{
			AL_CORE_ASSERT(s_ActiveLibrary);
			return std::filesystem::path(s_ActiveLibrary->GetConfig().LibraryDirectory) / s_ActiveLibrary->GetConfig().AudioCommandsRegistryPath;
		}

		static std::filesystem::path GetCacheDirectory()
		{
			AL_CORE_ASSERT(s_ActiveLibrary);
			return std::filesystem::path(s_ActiveLibrary->GetConfig().LibraryDirectory) / "Cache";
		}
    	
	private:
		void OnDeserialized();
    	
	private:
		LibraryConfig m_Config;

    	friend class LibrarySettingsWindow;
		friend class LibrarySerializer;

		inline static Ref<Library> s_ActiveLibrary;
    };
}