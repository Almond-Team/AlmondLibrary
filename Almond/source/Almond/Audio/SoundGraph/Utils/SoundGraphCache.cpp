#include "alpch.h"
#include "SoundGraphCache.h"
#include "Almond/Utils/FileSystem.h"

namespace Almond
{
    SoundGraphCache::SoundGraphCache(std::filesystem::path cacheFolder, uint32_t maxNumFilesToCache)
        : m_MaxNumFiles(maxNumFilesToCache), m_Folder(std::move(cacheFolder))
    {
        if (!FileSystem::Exists(m_Folder) || !FileSystem::IsDirectory(m_Folder))
            FileSystem::CreateDirectory(m_Folder);

        PurgeOldestFiles(m_MaxNumFiles);
    }

    SoundGraphCache::SoundGraphCache(uint32_t maxNumFilesToCache)
        : m_MaxNumFiles(maxNumFilesToCache)
    {
    }

    void SoundGraphCache::SetCacheDirectory(const std::filesystem::path& newCacheFolder)
    {
        if (newCacheFolder == m_Folder)
            return;

        {
            std::scoped_lock sl(m_Lock);
            m_Folder = newCacheFolder;
            if (!FileSystem::Exists(m_Folder) || !FileSystem::IsDirectory(m_Folder))
                FileSystem::CreateDirectory(m_Folder);
        }

        PurgeOldestFiles(m_MaxNumFiles);
    }

    void SoundGraphCache::StorePrototype(const char* key, const SoundGraph::Prototype& prototype) const
    {
        {
            const auto file = GetFileForKey(key);
            std::scoped_lock sl(m_Lock);
            FileStreamWriter writer(file);
			
            SoundGraph::Prototype::Serialize(&writer, prototype);
        }

        PurgeOldestFiles(m_MaxNumFiles);
    }

    Ref<SoundGraph::Prototype> SoundGraphCache::ReadPrototype(const char* key) const
    {
        std::scoped_lock sl(m_Lock);

        auto file = GetFileForKey(key);
        if (!std::filesystem::exists(file))
            return nullptr;

        FileStreamReader reader(file);

        auto prototype = Ref<SoundGraph::Prototype>::Create();
        SoundGraph::Prototype::Deserialize(&reader, *prototype);

        return prototype;
    }


} // namespace Almond
