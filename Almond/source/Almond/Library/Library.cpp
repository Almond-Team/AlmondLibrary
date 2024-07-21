#include "alpch.h"
#include "Library.h"

#include "Almond/Asset/AssetManager.h"
#include "Almond/Audio/AudioEngine.h"
#include "Almond/Audio/AudioEvents/AudioCommandRegistry.h"

#include "Almond/Physics/PhysicsSystem.h"

namespace Almond
{
    Library::Library()
    {
        m_AudioCommands = Ref<AudioCommandRegistry>::Create();
    }

    Library::~Library()
    {
    }

    void Library::SetActive(const Ref<Library>& Library)
    {
        if (s_ActiveLibrary)
        {
            s_AssetManager->Shutdown();
            s_AssetManager = nullptr;
            PhysicsSystem::Shutdown();
            AudioCommandRegistry::Shutdown();
        }

        s_ActiveLibrary = Library;
        if (s_ActiveLibrary)
        {
            PhysicsAPI::SetCurrentAPI(s_ActiveLibrary->GetConfig().CurrentPhysicsAPI);

            s_AssetManager = Ref<EditorAssetManager>::Create();
            PhysicsSystem::Init();

            MiniAudioEngine::Get().OnLibraryLoaded();

            // AudioCommandsRegistry must be deserialized after AssetManager,
            // otheriwse all of the command action targets are going to be invalid and cleared!
            WeakRef audioCommands = s_ActiveLibrary->m_AudioCommands;
            AudioCommandRegistry::Init(audioCommands);
        }
    }

    void Library::SetActiveRuntime(const Ref<Library>& Library, const Ref<AssetPack>& assetPack)
    {
        if (s_ActiveLibrary)
        {
            s_AssetManager = nullptr;
            PhysicsSystem::Shutdown();
            AudioCommandRegistry::Shutdown();
        }

        s_ActiveLibrary = Library;
        if (s_ActiveLibrary)
        {
            s_AssetManager = Ref<RuntimeAssetManager>::Create();
            GetRuntimeAssetManager()->SetAssetPack(assetPack);

            PhysicsSystem::Init();

            // AudioCommandsRegistry must be deserialized after AssetManager,
            // otherwise all of the command action targets are going to be invalid and cleared!
            WeakRef<AudioCommandRegistry> audioCommands = s_ActiveLibrary->m_AudioCommands;
            //if (!runtime)
            MiniAudioEngine::Get().OnLibraryLoaded();
            AudioCommandRegistry::Init(audioCommands);
        }
    }

    void Library::OnSerialized()
    {
        m_AudioCommands->WriteRegistryToFile(
            std::filesystem::path(m_Config.LibraryDirectory) / m_Config.AudioCommandsRegistryPath);
    }

    void Library::OnDeserialized()
    {
    }
}
