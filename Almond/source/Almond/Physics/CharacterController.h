#pragma once

#include "Almond/Core/Ref.h"
#include "Almond/Scene/Entity.h"

#include "PhysicsTypes.h"

#include <glm/glm.hpp>

namespace Almond
{
    class CharacterController : public RefCounted
    {
    public:
        virtual ~CharacterController() = default;

        virtual void SetGravityEnabled(bool enableGravity) = 0;
        virtual bool IsGravityEnabled() const = 0;

        virtual void SetSlopeLimit(float slopeLimit) = 0;
        virtual void SetStepOffset(float stepOffset) = 0;

        virtual bool IsGrounded() const = 0;

        virtual ECollisionFlags GetCollisionFlags() const = 0;

        virtual void Move(const glm::vec3& displacement) = 0;
        virtual void Jump(float jumpPower) = 0;

        virtual float GetSpeedDown() const = 0;

    private:
        virtual void PreSimulate(float deltaTime) {}
        virtual void Simulate(float deltaTime) = 0;

    private:
        friend class PhysicsScene;
    };
}
