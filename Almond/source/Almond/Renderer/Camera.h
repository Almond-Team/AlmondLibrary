#pragma once

#include <glm/glm.hpp>
#include <glm/ext/matrix_clip_space.hpp>

#include "Almond/Scene/Entity.h"

namespace Almond
{
<<<<<<< HEAD
	class Camera
=======
	class Camera : public Entity
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	{
	public:
		Camera();
		Camera(const glm::mat4& projection, const glm::mat4& unReversedProjection);
		Camera(float degFov, float width, float height, float nearP, float farP);
		virtual ~Camera() = default;

		[[nodiscard]] const glm::mat4& GetProjectionMatrix() const { return m_ProjectionMatrix; }
		[[nodiscard]] const glm::mat4& GetUnReversedProjectionMatrix() const { return m_UnReversedProjectionMatrix; }

		void SetProjectionMatrix(const glm::mat4 projection, const glm::mat4 unReversedProjection)
		{
			m_ProjectionMatrix = projection;
			m_UnReversedProjectionMatrix = unReversedProjection;
		}

		void SetPerspectiveProjectionMatrix(const float radFov, const float width, const float height, const float nearP, const float farP)
		{
			m_ProjectionMatrix = glm::perspectiveFov(radFov, width, height, nearP, farP);
			m_UnReversedProjectionMatrix = glm::perspectiveFov(radFov, width, height, nearP, farP);
		}

		void SetOrthoProjectionMatrix(const float width, const float height, const float nearP, const float farP)
		{
			//TODO(Karim): Make sure this is correct.
			m_ProjectionMatrix = glm::ortho(-width * 0.5f, width * 0.5f, -height * 0.5f, height * 0.5f, nearP, farP);
			m_UnReversedProjectionMatrix = glm::ortho(-width * 0.5f, width * 0.5f, -height * 0.5f, height * 0.5f, nearP, farP);
		}

		[[nodiscard]] float GetExposure() const { return m_Exposure; }
		float& GetExposure() { return m_Exposure; }
		
	protected:
		float m_Exposure = 0.8f;
		
	private:
		glm::mat4 m_ProjectionMatrix = glm::mat4(1.0f);
		glm::mat4 m_UnReversedProjectionMatrix = glm::mat4(1.0f);
	};

}
