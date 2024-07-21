#include "alpch.h"
#include "AssetRegistry.h"

#include "Almond/Core/Application.h"

namespace Almond
{
#define AL_ASSETREGISTRY_LOG 0
#if AL_ASSETREGISTRY_LOG
    #define ASSET_LOG(...) AL_CORE_TRACE_TAG("ASSET", __VA_ARGS__)
#else
#define ASSET_LOG(...)
#endif

    const AssetMetadata& AssetRegistry::Get(const AssetHandle& handle) const
    {
        AL_CORE_ASSERT(m_AssetRegistry.contains(handle));
        ASSET_LOG("Retrieving const handle {}", handle);
        return m_AssetRegistry.at(handle);
    }

    void AssetRegistry::Set(const AssetHandle& handle, const AssetMetadata& metadata)
    {
        AL_CORE_ASSERT(metadata.Handle == handle);
        AL_CORE_ASSERT(handle != 0);
        AL_CORE_ASSERT(std::this_thread::get_id() == Application::GetMainThreadID(), "AssetRegistry::Set() has been called from other than the main thread!"); // Refer comments in EditorAssetManager
        m_AssetRegistry[handle] = metadata;
    }

    bool AssetRegistry::Contains(const AssetHandle& handle) const
    {
        ASSET_LOG("Contains handle {}", handle);
        return m_AssetRegistry.contains(handle);
    }

    size_t AssetRegistry::Remove(const AssetHandle& handle)
    {
        ASSET_LOG("Removing handle", handle);
        return m_AssetRegistry.erase(handle);
    }

    void AssetRegistry::Clear()
    {
        ASSET_LOG("Clearing registry");
        m_AssetRegistry.clear();
    }
}
