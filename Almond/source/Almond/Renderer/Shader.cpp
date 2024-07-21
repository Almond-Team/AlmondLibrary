#include "alpch.h"
#include "Shader.h"

#include <utility>

#include "Almond/Renderer/Renderer.h"
#include "Almond/Platform/Vulkan/VulkanShader.h"

#if AL_HAS_SHADER_COMPILER
#include "Almond/Platform/Vulkan/ShaderCompiler/VulkanShaderCompiler.h"
#endif

#include "Almond/Renderer/RendererAPI.h"
#include "Almond/Renderer/ShaderPack.h"

namespace Almond
{
    Ref<Shader> Shader::Create(const std::string& filepath, bool forceCompile, bool disableOptimization)
    {
        Ref<Shader> result = nullptr;

        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
            case RendererAPIType::Vulkan:
                result = Ref<VulkanShader>::Create(filepath, forceCompile, disableOptimization);
                break;
        }
        return result;
    }

    Ref<Shader> Shader::CreateFromString(const std::string& source)
    {
        Ref<Shader> result = nullptr;

        switch (RendererAPI::Current())
        {
            case RendererAPIType::None: return nullptr;
        }
        return result;
    }

    ShaderLibrary::ShaderLibrary()
    {
    }

    ShaderLibrary::~ShaderLibrary()
    {
    }

    void ShaderLibrary::Add(const Ref<Shader>& shader)
    {
        auto& name = shader->GetName();
        AL_CORE_ASSERT(!m_Shaders.contains(name));
        m_Shaders[name] = shader;
    }

    void ShaderLibrary::Load(std::string_view path, bool forceCompile, bool disableOptimization)
    {
        Ref<Shader> shader;
        if (!forceCompile && m_ShaderPack)
        {
            if (m_ShaderPack->Contains(path))
                shader = m_ShaderPack->LoadShader(path);
        }
        else
        {
            // Try compile from source
            // Unavailable at runtime
#if AL_HAS_SHADER_COMPILER
			shader = VulkanShaderCompiler::Compile(path, forceCompile, disableOptimization);
#endif
        }

        auto& name = shader->GetName();
        AL_CORE_ASSERT(!m_Shaders.contains(name));
        m_Shaders[name] = shader;
    }

    void ShaderLibrary::Load(std::string_view name, const std::string& path)
    {
        AL_CORE_ASSERT(!m_Shaders.contains(std::string(name)));
        m_Shaders[std::string(name)] = Shader::Create(path);
    }

    void ShaderLibrary::LoadShaderPack(const std::filesystem::path& path)
    {
        m_ShaderPack = Ref<ShaderPack>::Create(path);
        if (!m_ShaderPack->IsLoaded())
        {
            m_ShaderPack = nullptr;
            AL_CORE_ERROR("Could not load shader pack: {}", path.string());
        }
    }

    const Ref<Shader>& ShaderLibrary::Get(const std::string& name) const
    {
        AL_CORE_ASSERT(m_Shaders.contains(name));
        return m_Shaders.at(name);
    }

    ShaderUniform::ShaderUniform(std::string name, const ShaderUniformType type, const uint32_t size,
                                 const uint32_t offset)
        : m_Name(std::move(name)), m_Type(type), m_Size(size), m_Offset(offset)
    {
    }

    constexpr std::string_view ShaderUniform::UniformTypeToString(const ShaderUniformType type)
    {
        if (type == ShaderUniformType::Bool)
        {
            return std::string("Boolean");
        }
        if (type == ShaderUniformType::Int)
        {
            return std::string("Int");
        }
        if (type == ShaderUniformType::Float)
        {
            return std::string("Float");
        }

        return std::string("None");
    }
}
