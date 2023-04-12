#pragma once

#include "Almond/Physics/CharacterController.h"

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Character/CharacterVirtual.h>

namespace Almond
{
	class JoltCharacterController : public CharacterController
	{
	public:
		JoltCharacterController(Entity entity);
		~JoltCharacterController();

		virtual void SetGravityEnabled(bool enableGravity) override { m_HasGravity = enableGravity; }
		virtual bool IsGravityEnabled() const override { return m_HasGravity; }

		virtual void SetSlopeLimit(float slopeLimit) override;
		virtual void SetStepOffset(float stepOffset) override;

		virtual bool IsGrounded() const override;

		virtual ECollisionFlags GetCollisionFlags() const override { return m_CollisionFlags; }

		virtual void Move(const glm::vec3& displacement) override;
		virtual void Jump(float jumpPower) override;

		virtual float GetSpeedDown() const override { return m_Controller->GetLinearVelocity().GetY(); }

	private:
		virtual void PreSimulate(float deltaTime) override;
		virtual void Simulate(float deltaTime) override;

		void UpdateStairWalking(float deltaTime, const JPH::Vec3& oldPosition);

		void Create();

		class Listener : public JPH::CharacterContactListener
		{
		public:
			Listener(JoltCharacterController* characterController)
				: m_CharacterController(characterController) {}

			void OnContactAdded(const JPH::CharacterVirtual* inCharacter, const JPH::BodyID& inBodyID2, const JPH::SubShapeID& inSubShapeID2, JPH::Vec3Arg inContactPosition, JPH::Vec3Arg inContactNormal, JPH::CharacterContactSettings& ioSettings);

		private:
			JoltCharacterController* m_CharacterController;
		};

	private:
		Entity m_Entity;
		Listener m_Listener;

		JPH::Ref<JPH::CharacterVirtual> m_Controller;

		float m_JumpPower = 0.0f;
		glm::vec3 m_Displacement = {};   // displacement (if any) for next update (comes from Move() calls)
		glm::vec3 m_DesiredVelocity = {};
		bool m_HasGravity = true;
		bool m_AllowSliding = false;
		float m_StepOffset = 0.0f;

		ECollisionFlags m_CollisionFlags = ECollisionFlags::None;

	private:
		friend class JoltScene;
	};
}
