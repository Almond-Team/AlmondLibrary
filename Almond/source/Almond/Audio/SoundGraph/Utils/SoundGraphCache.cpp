#include "alpch.h"
#include "SoundGraphCache.h"

namespace Almond
{
    SoundGraphCache::SoundGraphCache(std::filesystem::path cacheFolder, uint32_t maxNumFilesToCache)
        : m_MaxNumFiles(maxNumFilesToCache), m_Folder(std::move(cacheFolder))
    {
        if (!std::filesystem::exists(m_Folder) || !std::filesystem::is_directory(m_Folder))
        {
            std::filesystem::create_directory(m_Folder);
        }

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
            if (!std::filesystem::exists(m_Folder) || !std::filesystem::is_directory(m_Folder))
            {
                std::filesystem::create_directory(m_Folder);
            }
        }

        PurgeOldestFiles(m_MaxNumFiles);
    }

    void SoundGraphCache::StorePrototype(const char* key, const SoundGraph::Prototype& prototype)
    {
        {
            const auto file = GetFileForKey(key);
            std::scoped_lock sl(m_Lock);
            FileStreamWriter writer(file);
			
            SoundGraph::Prototype::Serialize(&writer, prototype);
        }

        PurgeOldestFiles(m_MaxNumFiles);
    }

    Ref<SoundGraph::Prototype> SoundGraphCache::ReadPrototype(const char* key)
    {
        std::scoped_lock sl(m_Lock);

        const auto file = GetFileForKey(key);
        if (!std::filesystem::exists(file)) return nullptr;

        FileStreamReader reader(file);

        auto prototype = Ref<SoundGraph::Prototype>::Create();
        SoundGraph::Prototype::Deserialize(&reader, *prototype);

        return prototype;
    }
}

