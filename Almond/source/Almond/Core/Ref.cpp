#include "alpch.h"
#include "Ref.h"

#include <unordered_set>

namespace Almond
{
    static std::unordered_set<void*> s_LiveReferences;
    static std::mutex s_LiveReferenceMutex;

    namespace RefUtils {

        void AddToLiveReferences(void* instance)
        {
            std::scoped_lock<std::mutex> lock(s_LiveReferenceMutex);
            AL_CORE_ASSERT(instance);
            s_LiveReferences.insert(instance);
        }

        void RemoveFromLiveReferences(void* instance)
        {
            std::scoped_lock<std::mutex> lock(s_LiveReferenceMutex);
            AL_CORE_ASSERT(instance);
            AL_CORE_ASSERT(s_LiveReferences.contains(instance));
            s_LiveReferences.erase(instance);
        }

        bool IsLive(void* instance)
        {
            AL_CORE_ASSERT(instance);
            return s_LiveReferences.contains(instance);
        }
    }
}