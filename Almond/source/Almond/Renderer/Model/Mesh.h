#pragma once

#include "Almond/Core/Base.h"
#include <glm/glm.hpp>

namespace Almond
{
	class Mesh
	{
	public:
		virtual ~Mesh() = default;

		virtual void Render() = 0;
		virtual void Render(uint32_t drawIndex, uint32_t primID) = 0;
		virtual void Render(uint32_t instances, const glm::mat4* wvpMats, const glm::mat4* worldMats) = 0;

		[[nodiscard]] virtual glm::mat4 GetWorldTransform() { return m_WorldTransform; }

	private:
		glm::mat4 m_WorldTransform{};

	public:
		static Ref<Mesh> Create(const std::string& filepath);
	};
}
