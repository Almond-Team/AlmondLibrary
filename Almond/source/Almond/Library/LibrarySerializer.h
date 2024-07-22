#pragma once

#include "Library.h"

#include <string>

namespace Almond
{
    class LibrarySerializer
    {
    public:
        LibrarySerializer(const Ref<Library>& Library);

        void Serialize(const std::filesystem::path& filepath);
        bool SerializeRuntime(const std::filesystem::path& filepath);
        bool Deserialize(const std::filesystem::path& filepath);
        bool DeserializeRuntime(const std::filesystem::path& filepath);

    private:
        Ref<Library> m_Library;
    };
}
