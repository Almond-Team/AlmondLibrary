#include "alpch.h"
#include "JoltUtils.h"

namespace Almond::JoltUtils
{
    JPH::Vec3 ToJoltVector(const glm::vec3& vector) { return { vector.x, vector.y, vector.z }; }
    JPH::Quat ToJoltQuat(const glm::quat& quat) { return { quat.x, quat.y, quat.z, quat.w }; }

    glm::vec3 FromJoltVector(const JPH::Vec3& vector) { return { vector.GetX(), vector.GetY(), vector.GetZ() }; }
    glm::quat FromJoltQuat(const JPH::Quat& quat) { return { quat.GetW(), quat.GetX(), quat.GetY(), quat.GetZ() }; }

    JPH::EMotionQuality ToJoltMotionQuality(ECollisionDetectionType collisionType)
    {
        switch (collisionType)
        {
            case ECollisionDetectionType::Discrete: return JPH::EMotionQuality::Discrete;
            case ECollisionDetectionType::Continuous: return JPH::EMotionQuality::LinearCast;
        }

        return JPH::EMotionQuality::Discrete;
    }

    JPH::EMotionType ToJoltMotionType(EBodyType bodyType)
    {
        switch (bodyType)
        {
            case EBodyType::Static: return JPH::EMotionType::Static;
            case EBodyType::Dynamic: return JPH::EMotionType::Dynamic;
            case EBodyType::Kinematic: return JPH::EMotionType::Kinematic;
        }

        return JPH::EMotionType::Static;
    }
}
