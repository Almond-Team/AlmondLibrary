#pragma once

#include "Library.h"

namespace Almond
{
    class LibrarySerializer
    {
    public:
        LibrarySerializer(const Ref<Library>& project);

        void Serialize(const std::filesystem::path& filepath);
        bool Deserialize(const std::filesystem::path& filepath);
        
    private:
        Ref<Library> m_Library;
    };
}
