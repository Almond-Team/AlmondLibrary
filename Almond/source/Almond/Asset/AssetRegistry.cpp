#include "alpch.h"
#include "AssetRegistry.h"

namespace Almond {

#define AL_ASSETREGISTRY_LOG 0
#if AL_ASSETREGISTRY_LOG
#define ASSET_LOG(...) AL_CORE_TRACE_TAG("ASSET", __VA_ARGS__)
#else 
#define ASSET_LOG(...)
#endif

	static std::mutex s_AssetRegistryMutex;

	AssetMetadata& AssetRegistry::operator[](const AssetHandle& handle)
	{
		std::scoped_lock lock(s_AssetRegistryMutex);

		ASSET_LOG("Retrieving handle {}", handle);
		return m_AssetRegistry[handle];
	}

	const AssetMetadata& AssetRegistry::Get(const AssetHandle& handle) const
	{
		std::scoped_lock lock(s_AssetRegistryMutex);

		AL_CORE_ASSERT(m_AssetRegistry.contains(handle))
		ASSET_LOG("Retrieving const handle {}", handle);
		return m_AssetRegistry.at(handle);
	}

	AssetMetadata& AssetRegistry::Get(const AssetHandle& handle)
	{
		std::scoped_lock lock(s_AssetRegistryMutex);

		ASSET_LOG("Retrieving handle {}", handle);
		return m_AssetRegistry[handle];
	}

	bool AssetRegistry::Contains(const AssetHandle& handle) const
	{
		std::scoped_lock lock(s_AssetRegistryMutex);

		ASSET_LOG("Contains handle {}", handle);
		return m_AssetRegistry.contains(handle);
	}

	size_t AssetRegistry::Remove(const AssetHandle& handle)
	{
		std::scoped_lock lock(s_AssetRegistryMutex);

		ASSET_LOG("Removing handle", handle);
		return m_AssetRegistry.erase(handle);
	}

	void AssetRegistry::Clear()
	{
		std::scoped_lock lock(s_AssetRegistryMutex);

		ASSET_LOG("Clearing registry");
		m_AssetRegistry.clear();
	}
}