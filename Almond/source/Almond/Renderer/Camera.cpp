#include "alpch.h"
#include "Camera.h"

using namespace Almond;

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
}