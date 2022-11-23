#include "alpch.h"
#include "Shader.h"

#include "Almond/Renderer/Renderer.h"
#include "Platform/OpenGL/OpenGLShader.h"

using namespace Almond;

Ref<Shader> Shader::Create(const std::string& filepath)
{
	switch (Renderer::GetAPI())
	{
		case RendererAPI::API::None:    AL_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
		case RendererAPI::API::OpenGL:  return CreateRef<OpenGLShader>(filepath);
	}

	AL_CORE_ASSERT(false, "Unknown RendererAPI!");
	return nullptr;
}

Ref<Shader> Shader::Create(const std::string& name, const std::string& vertexSrc, const std::string& fragmentSrc)
{
	switch (Renderer::GetAPI())
	{
		case RendererAPI::API::None:    AL_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
		case RendererAPI::API::OpenGL:  return CreateRef<OpenGLShader>(name, vertexSrc, fragmentSrc);
	}

	AL_CORE_ASSERT(false, "Unknown RendererAPI!");
	return nullptr;
}

void ShaderLibrary::Add(const std::string& name, const Ref<Shader>& shader)
{
	AL_CORE_ASSERT(!Exists(name), "Shader already exists!");
	m_Shaders[name] = shader;
}

void ShaderLibrary::Add(const Ref<Shader>& shader)
{
	auto& name = shader->GetName();
	Add(name, shader);
}

Ref<Shader> ShaderLibrary::Load(const std::string& filepath)
{
	auto shader = Shader::Create(filepath);
	Add(shader);
	return shader;
}

Ref<Shader> ShaderLibrary::Load(const std::string& name, const std::string& filepath)
{
	auto shader = Shader::Create(filepath);
	Add(name, shader);
	return shader;
}

Ref<Shader> ShaderLibrary::Get(const std::string& name)
{
	AL_CORE_ASSERT(Exists(name), "Shader not found!");
	return m_Shaders[name];
}

bool ShaderLibrary::Exists(const std::string& name) const
{
	return m_Shaders.contains(name);
}


// Set value methods
template<typename T>
void Shader::SetValue(const std::string& name, T value)
{
	AL_CORE_ASSERT(false, "Unknown value type to set into shader");
}

template<>
void Shader::SetValue<Int>(const std::string& name, Int value)
{
	SetInt(name, value);
}

template<>
void Shader::SetValue<Float>(const std::string& name, float value)
{
	SetFloat(name, value);
}

template<>
void Shader::SetValue<Float3>(const std::string& name, const glm::vec3& value)
{
	SetFloat3(name, value);
}

template<>
void Shader::SetValue<Float4>(const std::string& name, const glm::vec4& value)
{
	SetFloat4(name, value);
}

template<>
void Shader::SetValue<Mat4>(const std::string& name, const glm::mat4& value)
{
	SetMat4(name, value);
}

template<typename T>
void Shader::SetValuesArray(const std::string& name, T value, uint32_t count)
{
	AL_CORE_ASSERT(false, "Unknown values type to set into shader");
}

template<>
void Shader::SetValuesArray<IntArray>(const std::string& name, int* values, uint32_t count)
{
	SetIntArray(name, values, count);
}