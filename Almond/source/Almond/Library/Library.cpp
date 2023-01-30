#include "alpch.h"
#include "Library.h"

#include "Almond/Asset/AssetManager.h"
#include "Almond/Audio/AudioEvents/AudioCommandRegistry.h"

#include "Almond/Physics/3D/PhysicsSystem.h"

namespace Almond
{
    void Library::SetActive(Ref<Library> project)
    {
        if (s_ActiveLibrary)
        {
            AssetManager::Shutdown();
            PhysicsSystem::Shutdown();
        }

        s_ActiveLibrary = project;
        if (s_ActiveLibrary)
        {
            AssetManager::Init();
            PhysicsSystem::Init();
            AudioCommandRegistry::Init();
        }
    }

    void Library::OnDeserialized()
    {
    }
}
