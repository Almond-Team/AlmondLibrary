#pragma once

#include "Almond//Scene/Components.h"
#include "Almond/Scene/Entity.h"
#include <glm/gtc/quaternion.hpp>

namespace Almond::Utils
{
    void ReorientAnimation(Entity &entity, const glm::quat &oldRotation, const glm::quat &newRotation);
}
