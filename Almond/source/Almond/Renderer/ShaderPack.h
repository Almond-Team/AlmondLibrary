#pragma once

#include "Shader.h"

#include "Almond/Serialization/Serialization.h"
#include "Almond/Serialization/ShaderPackFile.h"

#include <filesystem>

namespace Almond
{
    class ShaderPack : public RefCounted
    {
    public:
        ShaderPack() = default;
        ShaderPack(const std::filesystem::path& path);

        bool IsLoaded() const { return m_Loaded; }
        bool Contains(std::string_view name) const;

        Ref<Shader> LoadShader(std::string_view name) const;

        static Ref<ShaderPack> CreateFromLibrary(Ref<ShaderLibrary> shaderLibrary, const std::filesystem::path& path);

    private:
        bool m_Loaded = false;
        ShaderPackFile m_File;
        std::filesystem::path m_Path;
    };
}
