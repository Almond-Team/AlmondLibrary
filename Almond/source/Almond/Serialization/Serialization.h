#pragma once

#include <map>
#include <vector>

namespace Almond
{
    template <typename T>
    class SBuffer
    {
    private:
        T* m_Buffer = nullptr;
    };

    template <typename T, bool SerializeSize = true>
    class SArray
    {
    private:
        std::vector<T> m_Array;
    };

    template <typename Key, typename Value, bool SerializeSize = true>
    class SMap
    {
    private:
        std::map<Key, Value> m_Map;
    };
}
