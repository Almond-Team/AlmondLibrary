#include "alpch.h"
#include "Camera.h"

using namespace Almond;

<<<<<<< HEAD
Camera::Camera()
{
}

Camera::Camera(const glm::mat4& projection, const glm::mat4& unReversedProjection)
	:  m_ProjectionMatrix(projection), m_UnReversedProjectionMatrix(unReversedProjection)
{
}

Camera::Camera(const float degFov, const float width, const float height, const float nearP, const float farP)
	: m_ProjectionMatrix(glm::perspectiveFov(glm::radians(degFov), width, height, farP, nearP)), m_UnReversedProjectionMatrix(glm::perspectiveFov(glm::radians(degFov), width, height, nearP, farP))
{
=======
Camera::Camera() : Entity()
{
	AddComponent<CameraComponent>();
}

Camera::Camera(const glm::mat4& projection, const glm::mat4& unReversedProjection)
	: Entity(), m_ProjectionMatrix(projection), m_UnReversedProjectionMatrix(unReversedProjection)
{
	AddComponent<CameraComponent>();
}

Camera::Camera(const float degFov, const float width, const float height, const float nearP, const float farP)
	: Entity(), m_ProjectionMatrix(glm::perspectiveFov(glm::radians(degFov), width, height, farP, nearP)), m_UnReversedProjectionMatrix(glm::perspectiveFov(glm::radians(degFov), width, height, nearP, farP))
{
	AddComponent<CameraComponent>();
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
}