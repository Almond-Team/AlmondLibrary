#pragma once

#include "Almond/Asset/AssetManager/EditorAssetManager.h"
#include "Almond/Asset/AssetManager/RuntimeAssetManager.h"
#include "Almond/Core/Ref.h"
#include "Almond/Physics/PhysicsAPI.h"

#include <filesystem>
#include <format>


namespace Almond
{
    class AudioCommandRegistry;

    struct LibraryConfig
    {
        std::string Name;

        std::string AssetDirectory = "Assets";
        std::string AssetRegistryPath = "Assets/AssetRegistry.alr";

        std::string AudioCommandsRegistryPath = "Assets/AudioCommandsRegistry.hzr";

        std::string MeshPath = "Assets/Meshes";
        std::string MeshSourcePath = "Assets/Meshes/Source";

        std::string AnimationPath;

        std::string DefaultNamespace;

        std::string StartScene;

        bool AutomaticallyReloadAssembly;

        bool EnableAutoSave = false;
        int AutoSaveIntervalSeconds = 300;

        PhysicsAPIType CurrentPhysicsAPI = PhysicsAPIType::Jolt;

        // Not serialized
        std::string LibraryFileName;
        std::string LibraryDirectory;

        // Runtime only
        AssetHandle StartSceneHandle;
    };

    class Library : public RefCounted
    {
    public:
        Library();
        ~Library() override;

        const LibraryConfig& GetConfig() const { return m_Config; }

        static Ref<Library> GetActive() { return s_ActiveLibrary; }
        static void SetActive(const Ref<Library>& library);
        static void SetActiveRuntime(const Ref<Library>& Library, const Ref<AssetPack>& assetPack);

        static Ref<AssetManagerBase> GetAssetManager() { return s_AssetManager; }
        static Ref<EditorAssetManager> GetEditorAssetManager() { return s_AssetManager.As<EditorAssetManager>(); }
        static Ref<RuntimeAssetManager> GetRuntimeAssetManager() { return s_AssetManager.As<RuntimeAssetManager>(); }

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

        std::filesystem::path GetAssetDirectory() const
        {
            return std::filesystem::path(GetConfig().LibraryDirectory) / GetConfig().AssetDirectory;
        }

        static std::filesystem::path GetActiveAssetDirectory()
        {
            AL_CORE_ASSERT(s_ActiveLibrary);
            return s_ActiveLibrary->GetAssetDirectory();
        }

        static std::filesystem::path GetAssetRegistryPath()
        {
            AL_CORE_ASSERT(s_ActiveLibrary);
            return std::filesystem::path(s_ActiveLibrary->GetConfig().LibraryDirectory) / s_ActiveLibrary->GetConfig().
                AssetRegistryPath;
        }

        static std::filesystem::path GetMeshPath()
        {
            AL_CORE_ASSERT(s_ActiveLibrary);
            return std::filesystem::path(s_ActiveLibrary->GetConfig().LibraryDirectory) / s_ActiveLibrary->GetConfig().
                MeshPath;
        }

        static std::filesystem::path GetAnimationPath()
        {
            AL_CORE_ASSERT(s_ActiveLibrary);
            return std::filesystem::path(s_ActiveLibrary->GetConfig().LibraryDirectory) / s_ActiveLibrary->GetConfig().
                AnimationPath;
        }

        static std::filesystem::path GetAudioCommandsRegistryPath()
        {
            AL_CORE_ASSERT(s_ActiveLibrary);
            return std::filesystem::path(s_ActiveLibrary->GetConfig().LibraryDirectory) / s_ActiveLibrary->GetConfig().
                AudioCommandsRegistryPath;
        }

        static std::filesystem::path GetCacheDirectory()
        {
            AL_CORE_ASSERT(s_ActiveLibrary);
            return std::filesystem::path(s_ActiveLibrary->GetConfig().LibraryDirectory) / "Cache";
        }

    private:
        void OnSerialized();
        void OnDeserialized();

        LibraryConfig m_Config;
        Ref<AudioCommandRegistry> m_AudioCommands;
        inline static Ref<AssetManagerBase> s_AssetManager;

        friend class LibrarySettingsWindow;
        friend class LibrarySerializer;

        inline static Ref<Library> s_ActiveLibrary;
    };
}
