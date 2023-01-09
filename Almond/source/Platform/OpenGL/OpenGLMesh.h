#pragma once

#include "Almond/Renderer/Model/Mesh.h"
#include "Almond/Renderer/Texture.h"

#include <assimp/scene.h>
#include <assimp/postprocess.h>

namespace Almond
{
	class OpenGLMesh : public Mesh
	{
	public:
		OpenGLMesh(const std::string& filepath);
		virtual ~OpenGLMesh();

		virtual void Render() override;
		virtual void Render(uint32_t drawIndex, uint32_t primID) override;
		virtual void Render(uint32_t instances, const glm::mat4* wvpMats, const glm::mat4* worldMats) override;

	private:
		void Clear();

		bool InitFromScene(const aiScene* scene, const std::string& filename);

		void GetVerticesAndIndices(const aiScene* scene, uint32_t& vertices, uint32_t& indices);

		void ReverseSpace(uint32_t vertices, uint32_t indices);

		void InitAllMeshes(const aiScene* scene);
		void InitMesh(const aiMesh* scene);
		void InitMaterials(const aiScene* scene, const std::string& filename);

	private:
		std::vector<Ref<Texture2D>> m_Textures;
	};
}
