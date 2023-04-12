#include "alpch.h"
#include "JoltCharacterController.h"
#include "JoltUtils.h"
#include "JoltAPI.h"
#include "JoltScene.h"
#include "JoltMaterial.h"

#include "Almond/Physics/PhysicsSystem.h"

#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>

namespace Almond
{
	JoltCharacterController::JoltCharacterController(Entity entity)
		: m_Entity(entity), m_Listener(this)
	{
		Create();
	}

	JoltCharacterController::~JoltCharacterController()
	{
		m_Controller->Release();
	}

	void JoltCharacterController::SetSlopeLimit(float slopeLimit)
	{
		m_Controller->SetMaxSlopeAngle(glm::radians(slopeLimit));
	}

	void JoltCharacterController::SetStepOffset(float stepOffset)
	{
		m_StepOffset = stepOffset;
	}

	bool JoltCharacterController::IsGrounded() const
	{
		return m_Controller->GetGroundState() != JPH::CharacterBase::EGroundState::InAir;
	}

	void JoltCharacterController::Move(const glm::vec3& displacement)
	{
		m_Displacement += displacement;
	}

	void JoltCharacterController::Jump(float jumpPower)
	{
		m_JumpPower = jumpPower;
	}

	void JoltCharacterController::PreSimulate(float deltaTime)
	{
		m_DesiredVelocity = m_Displacement / deltaTime;
		m_Displacement = { 0.0f, 0.0f, 0.0f };

		// Cancel movement in opposite direction of normal when sliding
		JPH::CharacterVirtual::EGroundState groundState = m_Controller->GetGroundState();
		JPH::Vec3 desiredVelocity = JoltUtils::ToJoltVector(m_DesiredVelocity);
		if (groundState == JPH::CharacterVirtual::EGroundState::OnSteepGround)
		{
			JPH::Vec3 normal = m_Controller->GetGroundNormal();
			normal.SetY(0.0f);
			float dot = normal.Dot(desiredVelocity);
			if (dot < 0.0f)
			{
				desiredVelocity -= (dot * normal) / normal.LengthSq();
			}
		}

		JPH::Vec3 currentVerticalVelocity = JPH::Vec3(0, m_Controller->GetLinearVelocity().GetY(), 0);

		JPH::Vec3 groundVelocity = m_Controller->GetGroundVelocity();

		bool isGrounded = groundState == JPH::CharacterVirtual::EGroundState::OnGround;
		bool notJumping = (currentVerticalVelocity.GetY() - groundVelocity.GetY()) < 0.1f;

		JPH::Vec3 newVelocity;
		if (isGrounded && notJumping)
		{
			// Assume velocity of ground when on ground
			newVelocity = groundVelocity;

			// Jump
			if (m_JumpPower > 0.0f)
			{
				newVelocity += JPH::Vec3(0, m_JumpPower, 0);
				m_JumpPower = 0.0f;
			}
		}
		else
		{
			newVelocity = currentVerticalVelocity;
		}

		// Gravity
		newVelocity += JoltUtils::ToJoltVector(PhysicsSystem::GetSettings().Gravity) * deltaTime;

		// Player input
		newVelocity += desiredVelocity;

		// Update the velocity
		m_Controller->SetLinearVelocity(newVelocity);
	}

	void JoltCharacterController::Simulate(float deltaTime)
	{
		const JPH::Vec3 oldPosition = m_Controller->GetPosition();

		const auto& characterControllerComponent = m_Entity.GetComponent<CharacterControllerComponent>();

		bool groundToAir = m_Controller->GetGroundState() != JPH::CharacterBase::EGroundState::InAir;
		const JPH::Vec3 gravity = JoltUtils::ToJoltVector(PhysicsSystem::GetSettings().Gravity);

		const auto broadPhaseLayerFilter = JoltScene::GetJoltSystem().GetDefaultBroadPhaseLayerFilter(JPH::ObjectLayer(characterControllerComponent.LayerID));
		const auto layerFilter = JoltScene::GetJoltSystem().GetDefaultLayerFilter(JPH::ObjectLayer(characterControllerComponent.LayerID));
		auto* tempAllocator = dynamic_cast<JoltAPI*>(PhysicsSystem::GetAPI())->GetTempAllocator();

		m_Controller->Update(deltaTime, gravity, broadPhaseLayerFilter, layerFilter, {}, *tempAllocator);

		if (m_Controller->GetGroundState() != JPH::CharacterBase::EGroundState::InAir)
		{
			groundToAir = false;
		}

		UpdateStairWalking(deltaTime, oldPosition);
	}

	void JoltCharacterController::UpdateStairWalking(float deltaTime, const JPH::Vec3& oldPosition)
	{
		const float stepLength = glm::length(m_Displacement);

		if (stepLength <= 0.0f) return;

		JPH::Vec3 achievedHorizontalStep = m_Controller->GetPosition() - oldPosition;
		achievedHorizontalStep.SetY(0.0f);

		const JPH::Vec3 stepForwardNormalized = JoltUtils::ToJoltVector(m_Displacement) / stepLength;
		achievedHorizontalStep = glm::max(0.0f, achievedHorizontalStep.Dot(stepForwardNormalized)) * stepForwardNormalized;
		const float achievedHorizontalStepLength = achievedHorizontalStep.Length();

		// If we didn't move as far as we wanted and we're against a slope that's too steep
		if (achievedHorizontalStepLength + 1.0e-4f < stepLength && m_Controller->CanWalkStairs(JoltUtils::ToJoltVector(m_DesiredVelocity)))
		{
			// Calculate how much we should step forward
			// Note that we clamp the step forward to a minimum distance. This is done because at very high frame rates the delta time
			// may be very small, causing a very small step forward. If the step becomes small enough, we may not move far enough
			// horizontally to actually end up at the top of the step.
			const JPH::Vec3 stepForward = stepForwardNormalized * glm::max(0.02f, stepLength - achievedHorizontalStepLength);

			// Calculate how far to scan ahead for a floor. This is only used in case the floor normal at step_forward is too steep.
			// In that case an additional check will be performed at this distance to check if that normal is not too steep.
			const JPH::Vec3 stepForwardTest = stepForwardNormalized * 0.15f;

			const auto& characterControllerComponent = m_Entity.GetComponent<CharacterControllerComponent>();
			const auto broadPhaseLayerFilter = JoltScene::GetJoltSystem().GetDefaultBroadPhaseLayerFilter(JPH::ObjectLayer(characterControllerComponent.LayerID));
			const auto layerFilter = JoltScene::GetJoltSystem().GetDefaultLayerFilter(JPH::ObjectLayer(characterControllerComponent.LayerID));
			auto* tempAllocator = dynamic_cast<JoltAPI*>(PhysicsSystem::GetAPI())->GetTempAllocator();

			m_Controller->WalkStairs(deltaTime, JPH::Vec3(0.0f, m_StepOffset, 0.0f), stepForward, stepForwardTest, JPH::Vec3::sZero(), broadPhaseLayerFilter, layerFilter, { }, *tempAllocator);
		}
	}

	void JoltCharacterController::Create()
	{
		Ref<Scene> scene = Scene::GetScene(m_Entity.GetSceneUUID());
		AL_CORE_VERIFY(scene, "No scene active?");

		const auto transformComponent = scene->GetWorldSpaceTransform(m_Entity);
		const auto& characterControllerComponent = m_Entity.GetComponent<CharacterControllerComponent>();

		JPH::Ref settings = new JPH::CharacterVirtualSettings();
		settings->mMaxSlopeAngle = glm::max(0.0f, glm::cos(glm::radians(characterControllerComponent.SlopeLimitDeg)));
		m_StepOffset = characterControllerComponent.StepOffset;

		if (m_Entity.HasComponent<CapsuleColliderComponent>())
		{
			const auto& capsuleColliderComponent = m_Entity.GetComponent<CapsuleColliderComponent>();
			const float radiusScale = glm::max(transformComponent.Scale.x, transformComponent.Scale.z);

			JPH::Ref capsuleSettings = new JPH::CapsuleShapeSettings();
			capsuleSettings->mRadius = capsuleColliderComponent.Radius * radiusScale;
			capsuleSettings->mHalfHeightOfCylinder = capsuleColliderComponent.HalfHeight * transformComponent.Scale.y;
			capsuleSettings->mMaterial = JoltMaterial::FromColliderMaterial(capsuleColliderComponent.Material);

			const auto result = capsuleSettings->Create();

			if (result.HasError())
			{
				AL_CORE_ERROR("Failed to create CharacterController. Error: {}", result.GetError());
				return;
			}

			settings->mShape = result.Get();
		}
		else if (m_Entity.HasComponent<BoxColliderComponent>())
		{
			const auto& boxColliderComponent = m_Entity.GetComponent<BoxColliderComponent>();

			JPH::Ref boxSettings = new JPH::BoxShapeSettings();
			boxSettings->mHalfExtent = JoltUtils::ToJoltVector(boxColliderComponent.HalfSize * transformComponent.Scale);
			boxSettings->mMaterial = JoltMaterial::FromColliderMaterial(boxColliderComponent.Material);

			const auto result = boxSettings->Create();

			if (result.HasError())
			{
				AL_CORE_ERROR("Failed to create CharacterController. Error: {}", result.GetError());
				return;
			}

			settings->mShape = result.Get();
		}

		m_Controller = new JPH::CharacterVirtual(settings, JoltUtils::ToJoltVector(transformComponent.Translation), JoltUtils::ToJoltQuat(transformComponent.GetRotation()), &JoltScene::GetJoltSystem());
		m_Controller->SetListener(&m_Listener);
		m_HasGravity = !characterControllerComponent.DisableGravity;
	}

	void JoltCharacterController::Listener::OnContactAdded(const JPH::CharacterVirtual* inCharacter, const JPH::BodyID& inBodyID2, const JPH::SubShapeID& inSubShapeID2, JPH::Vec3Arg inContactPosition, JPH::Vec3Arg inContactNormal, JPH::CharacterContactSettings& ioSettings)
	{
		m_CharacterController->m_CollisionFlags = ECollisionFlags::None;

		if (inContactNormal.GetY() < 0.0f)
		{
			m_CharacterController->m_CollisionFlags |= ECollisionFlags::Below;
		}
		else if (inContactNormal.GetY() > 0.0f)
		{
			m_CharacterController->m_CollisionFlags |= ECollisionFlags::Above;
		}

		if (inContactNormal.GetX() != 0.0f || inContactNormal.GetZ() != 0.0f)
		{
			m_CharacterController->m_CollisionFlags |= ECollisionFlags::Sides;
		}
	}

}
