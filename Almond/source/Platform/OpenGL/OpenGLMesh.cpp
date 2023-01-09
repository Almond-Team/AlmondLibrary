#include "alpch.h"
#include "OpenGLMesh.h"

#include <glad/glad.h>

using namespace Almond;

OpenGLMesh::OpenGLMesh(const std::string& filepath)
{
	Clear();

	//glGenVertexArrays(1, &m_VAO);
	//glBindVertexArray(m_VAO);
}

OpenGLMesh::~OpenGLMesh()
{
	Clear();
}

void OpenGLMesh::Clear()
{
	for (uint32_t i = 0; i < m_Textures.size(); i++)
	{
		
	}
}
