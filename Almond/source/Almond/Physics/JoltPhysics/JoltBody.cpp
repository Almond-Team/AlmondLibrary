#include "alpch.h"
#include "JoltBody.h"

#include "JoltUtils.h"
#include "JoltShapes.h"
#include "JoltScene.h"
#include "JoltLayerInterface.h"

#include "Almond/Physics/PhysicsSystem.h"

#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>

#include <ranges>

namespace Almond
{
	JoltBody::JoltBody(JPH::BodyInterface& bodyInterface, Entity entity)
		: PhysicsBody(entity)
	{
		const auto& rigidBodyComponent = entity.GetComponent<RigidBodyComponent>();

		switch (rigidBodyComponent.BodyType)
		{
			case EBodyType::Static:
			{
				CreateStaticBody(bodyInterface);
				m_OldMotionType = JPH::EMotionType::Static;
				break;
			}
			case EBodyType::Dynamic:
			{
				CreateDynamicBody(bodyInterface);
				m_OldMotionType = JPH::EMotionType::Dynamic;
				break;
			}
		}
	}

	JoltBody::~JoltBody()
	{
		
	}

	void JoltBody::SetCollisionLayer(uint32_t layerID)
	{
		JoltScene::GetBodyInterface().SetObjectLayer(m_BodyID, static_cast<JPH::ObjectLayer>(layerID));
	}

	bool JoltBody::IsDynamic() const
	{
		return m_Entity.GetComponent<RigidBodyComponent>().BodyType == EBodyType::Dynamic;
	}

	void JoltBody::SetGravityEnabled(bool isEnabled)
	{
		const JPH::BodyLockWrite lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		lock.GetBody().GetMotionProperties()->SetGravityFactor(isEnabled ? 1.0f : 0.0f);
	}

	void JoltBody::AddForce(const glm::vec3& force, EForceMode forceMode, bool forceWake /*= true*/)
	{
		const JPH::BodyLockWrite lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		auto& body = lock.GetBody();

		switch (forceMode)
		{
			case EForceMode::Force:
			{
				body.AddForce(JoltUtils::ToJoltVector(force));
				break;
			}
			case EForceMode::Impulse:
			{
				body.AddImpulse(JoltUtils::ToJoltVector(force));
				break;
			}
			case EForceMode::VelocityChange:
			{
				body.SetLinearVelocityClamped(body.GetLinearVelocity() + JoltUtils::ToJoltVector(force));

				// Don't try to activate the body if the velocity is near zero
				if (body.GetLinearVelocity().IsNearZero()) return;

				break;
			}
			case EForceMode::Acceleration:
			{
				// Acceleration can be applied by adding it as a force divided by the inverse mass, since that negates
				// the mass inclusion in the integration steps (which is what differentiates a force being applied vs. an acceleration)
				body.AddForce(JoltUtils::ToJoltVector(force) / body.GetMotionProperties()->GetInverseMass());
				break;
			}
		}

		// Use the non-locking version of the body interface. We've already grabbed a lock for the body
		if (body.IsInBroadPhase() && !body.IsActive())
		{
			JoltScene::GetBodyInterface(false).ActivateBody(m_BodyID);
		}
	}

	void JoltBody::AddForce(const glm::vec3& force, const glm::vec3& location, EForceMode forceMode, bool forceWake /*= true*/)
	{
		const JPH::BodyLockWrite lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		auto& body = lock.GetBody();

		switch (forceMode)
		{
			case EForceMode::Force:
			{
				body.AddForce(JoltUtils::ToJoltVector(force), JoltUtils::ToJoltVector(location));
				break;
			}
			case EForceMode::Impulse:
			{
				body.AddImpulse(JoltUtils::ToJoltVector(force), JoltUtils::ToJoltVector(location));
				break;
			}
			case EForceMode::VelocityChange:
			{
				// NOTE(Peter): Can't change the velocity at a specific point as far as I can tell...
				body.SetLinearVelocityClamped(body.GetLinearVelocity() + JoltUtils::ToJoltVector(force));

				// Don't try to activate the body if the velocity is near zero
				if (body.GetLinearVelocity().IsNearZero()) return;

				break;
			}
			case EForceMode::Acceleration:
			{
				// Acceleration can be applied by adding it as a force divided by the inverse mass, since that negates
				// the mass inclusion in the integration steps (which is what differentiates a force being applied vs. an acceleration)
				body.AddForce(JoltUtils::ToJoltVector(force) / body.GetMotionProperties()->GetInverseMass(), JoltUtils::ToJoltVector(location));
				break;
			}
		}

		// Use the non-locking version of the body interface. We've already grabbed a lock for the body
		if (body.IsInBroadPhase() && !body.IsActive())
		{
			JoltScene::GetBodyInterface(false).ActivateBody(m_BodyID);
		}
	}

	void JoltBody::AddTorque(const glm::vec3& torque, bool forceWake /*= true*/)
	{
		JoltScene::GetBodyInterface().AddTorque(m_BodyID, JoltUtils::ToJoltVector(torque));
	}

	void JoltBody::ChangeTriggerState(bool isTrigger)
	{
		const JPH::BodyLockWrite lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		lock.GetBody().SetIsSensor(isTrigger);
	}

	bool JoltBody::IsTrigger() const
	{
		const JPH::BodyLockRead lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		return lock.GetBody().IsSensor();
	}

	float JoltBody::GetMass() const
	{
		const JPH::BodyLockRead lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		const JPH::Body& body = lock.GetBody();
		return 1.0f / body.GetMotionProperties()->GetInverseMass();
	}

	void JoltBody::SetMass(float mass)
	{
		const JPH::BodyLockWrite lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());

		JPH::Body& body = lock.GetBody();
		JPH::MassProperties massProperties = body.GetShape()->GetMassProperties();
		massProperties.ScaleToMass(mass);
		massProperties.mInertia(3, 3) = 1.0f;
		body.GetMotionProperties()->SetMassProperties(massProperties);
	}

	void JoltBody::SetLinearDrag(float inLinearDrag)
	{
		const JPH::BodyLockWrite lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		JPH::Body& body = lock.GetBody();
		body.GetMotionProperties()->SetLinearDamping(inLinearDrag);
	}

	void JoltBody::SetAngularDrag(float inAngularDrag)
	{
		const JPH::BodyLockWrite lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		JPH::Body& body = lock.GetBody();
		body.GetMotionProperties()->SetAngularDamping(inAngularDrag);
	}

	glm::vec3 JoltBody::GetLinearVelocity() const
	{
		return JoltUtils::FromJoltVector(JoltScene::GetBodyInterface().GetLinearVelocity(m_BodyID));
	}

	void JoltBody::SetLinearVelocity(const glm::vec3& inVelocity)
	{
		JoltScene::GetBodyInterface().SetLinearVelocity(m_BodyID, JoltUtils::ToJoltVector(inVelocity));
	}

	glm::vec3 JoltBody::GetAngularVelocity() const
	{
		return JoltUtils::FromJoltVector(JoltScene::GetBodyInterface().GetAngularVelocity(m_BodyID));
	}

	void JoltBody::SetAngularVelocity(const glm::vec3& inVelocity)
	{
		JoltScene::GetBodyInterface().SetAngularVelocity(m_BodyID, JoltUtils::ToJoltVector(inVelocity));
	}

	float JoltBody::GetMaxLinearVelocity() const
	{
		const JPH::BodyLockRead lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		return lock.GetBody().GetMotionProperties()->GetMaxLinearVelocity();
	}

	void JoltBody::SetMaxLinearVelocity(float inMaxVelocity)
	{
		const JPH::BodyLockWrite lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		lock.GetBody().GetMotionProperties()->SetMaxLinearVelocity(inMaxVelocity);
	}

	float JoltBody::GetMaxAngularVelocity() const
	{
		const JPH::BodyLockRead lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		return lock.GetBody().GetMotionProperties()->GetMaxAngularVelocity();
	}

	void JoltBody::SetMaxAngularVelocity(float inMaxVelocity)
	{
		const JPH::BodyLockWrite lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		lock.GetBody().GetMotionProperties()->SetMaxAngularVelocity(inMaxVelocity);
	}

	bool JoltBody::IsSleeping() const
	{
		const JPH::BodyLockRead lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		return !lock.GetBody().IsActive();
	}

	void JoltBody::SetSleepState(bool inSleep)
	{
		if (inSleep)
		{
			JoltScene::GetBodyInterface().DeactivateBody(m_BodyID);
		}
		else
		{
			JoltScene::GetBodyInterface().ActivateBody(m_BodyID);
		}
	}

	void JoltBody::AddRadialImpulse(const glm::vec3& origin, float radius, float strength, EFalloffMode falloff, bool velocityChange)
	{
		JPH::BodyLockRead readLock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(readLock.Succeeded());

		const JPH::Body& bodyRead = readLock.GetBody();

		const glm::vec3 centerOfMassPosition = JoltUtils::FromJoltVector(bodyRead.GetCenterOfMassPosition());

		readLock.ReleaseLock();

		glm::vec3 direction = centerOfMassPosition - origin;

		const float distance = glm::length(direction);

		if (distance > radius) return;

		direction = glm::normalize(direction);

		float impulseMagnitude = strength;

		if (falloff == EFalloffMode::Linear)
		{
			impulseMagnitude *= (1.0f - (distance / radius));
		}

		const glm::vec3 impulse = direction * impulseMagnitude;
		
		const JPH::BodyLockWrite writeLock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(writeLock.Succeeded());

		JPH::Body& bodyWrite = writeLock.GetBody();

		if (velocityChange)
		{
			const JPH::Vec3 linearVelocity = bodyWrite.GetLinearVelocity() + JoltUtils::ToJoltVector(impulse);
			bodyWrite.SetLinearVelocityClamped(linearVelocity);

			if (linearVelocity.IsNearZero()) return; // Return so that we don't active the body
		}
		else
		{
			bodyWrite.AddImpulse(JoltUtils::ToJoltVector(impulse));
		}

		if (!bodyWrite.IsActive())
		{
			JoltScene::GetBodyInterface(false).ActivateBody(m_BodyID);
		}
	}

	void JoltBody::SetCollisionDetectionMode(ECollisionDetectionType collisionDetectionMode)
	{
		const JPH::BodyLockWrite bodyLock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(bodyLock.Succeeded());
		JPH::Body& body = bodyLock.GetBody();
		body.GetMotionProperties()->SetMotionQuality(JoltUtils::ToJoltMotionQuality(collisionDetectionMode));
	}

	void JoltBody::SetKinematic(bool isKinematic)
	{
		const JPH::BodyLockWrite bodyLock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(bodyLock.Succeeded());
		JPH::Body& body = bodyLock.GetBody();
		body.SetMotionType(isKinematic ? JPH::EMotionType::Kinematic : m_OldMotionType);

		auto entityScene = Scene::GetScene(m_Entity.GetSceneUUID());

		if (isKinematic)
		{
			entityScene->GetPhysicsScene().As<JoltScene>()->MarkKinematic(this);
		}
		else
		{
			entityScene->GetPhysicsScene().As<JoltScene>()->UnmarkKinematic(this);
		}
	}

	void JoltBody::SetKinematicTarget(const glm::vec3& targetPosition, const glm::quat& targetRotation)
	{
		m_KinematicTargetPosition = targetPosition;
		m_KinematicTargetRotation = targetRotation;
	}

	void JoltBody::GetKinematicTarget(glm::vec3& outTargetPosition, glm::quat& outTargetRotation) const
	{
		outTargetPosition = m_KinematicTargetPosition;
		outTargetRotation = m_KinematicTargetRotation;
	}

	bool JoltBody::IsKinematic() const
	{
		const JPH::BodyLockRead bodyLock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(bodyLock.Succeeded());
		const JPH::Body& body = bodyLock.GetBody();
		return body.GetMotionType() == JPH::EMotionType::Kinematic;
	}

	void JoltBody::SetTranslation(const glm::vec3& translation, bool autoWake /*= true*/)
	{
		const JPH::BodyLockWrite bodyLock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(bodyLock.Succeeded())
		const JPH::Body& body = bodyLock.GetBody();

		JoltScene::GetBodyInterface(false).SetPosition(m_BodyID, JoltUtils::ToJoltVector(translation), JPH::EActivation::DontActivate);

		if (autoWake && body.IsInBroadPhase() && !body.IsActive())
		{
			JoltScene::GetBodyInterface(false).ActivateBody(m_BodyID);
		}

		if (body.IsStatic())
		{
			auto entityScene = Scene::GetScene(m_Entity.GetSceneUUID());
			entityScene->GetPhysicsScene()->MarkForSynchronization(this);
		}
	}

	glm::vec3 JoltBody::GetTranslation() const
	{
		return JoltUtils::FromJoltVector(JoltScene::GetBodyInterface().GetPosition(m_BodyID));
	}

	void JoltBody::SetRotation(const glm::quat& rotation, bool autoWake /*= true*/)
	{
		const JPH::BodyLockWrite bodyLock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(bodyLock.Succeeded());
		const JPH::Body& body = bodyLock.GetBody();

		JoltScene::GetBodyInterface(false).SetRotation(m_BodyID, JoltUtils::ToJoltQuat(rotation), JPH::EActivation::DontActivate);

		if (autoWake && body.IsInBroadPhase() && !body.IsActive())
		{
			JoltScene::GetBodyInterface(false).ActivateBody(m_BodyID);
		}

		if (body.IsStatic())
		{
			auto entityScene = Scene::GetScene(m_Entity.GetSceneUUID());
			entityScene->GetPhysicsScene()->MarkForSynchronization(this);
		}
	}

	glm::quat JoltBody::GetRotation() const
	{
		return JoltUtils::FromJoltQuat(JoltScene::GetBodyInterface().GetRotation(m_BodyID));
	}

	void JoltBody::Rotate(const glm::vec3& inRotationTimesDeltaTime)
	{
		const JPH::BodyLockWrite bodyLock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(bodyLock.Succeeded());
		bodyLock.GetBody().AddRotationStep(JoltUtils::ToJoltVector(inRotationTimesDeltaTime));
	}

	void JoltBody::OnAxisLockUpdated(bool forceWake)
	{
		const JPH::BodyLockWrite bodyLock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(bodyLock.Succeeded());

		if (m_AxisLockConstraint)
		{
			JoltScene::GetJoltSystem().RemoveConstraint(m_AxisLockConstraint);
			m_AxisLockConstraint = nullptr;
		}

		// Don't recreate if we have no locked axes
		if (m_LockedAxes != EActorAxis::None)
		{
			CreateAxisLockConstraint(bodyLock.GetBody());
		}
	}

	void JoltBody::CreateStaticBody(JPH::BodyInterface& bodyInterface)
	{
		Ref<Scene> scene = Scene::GetScene(m_Entity.GetSceneUUID());
		AL_CORE_VERIFY(scene, "No scene active?");

		const TransformComponent worldTransform = scene->GetWorldSpaceTransform(m_Entity);
		const auto& rigidBodyComponent = m_Entity.GetComponent<RigidBodyComponent>();

		CreateCollisionShapesForEntity(m_Entity);

		if (m_Shapes.empty()) return;

		JPH::Shape* firstShape = nullptr;

		if (m_Shapes.contains(ShapeType::CompoundShape))
		{
			firstShape = static_cast<JPH::Shape*>(m_Shapes.at(ShapeType::CompoundShape)[0]->GetNativeShape());
		}
		else if (m_Shapes.contains(ShapeType::MutableCompoundShape))
		{
			firstShape = static_cast<JPH::Shape*>(m_Shapes.at(ShapeType::MutableCompoundShape)[0]->GetNativeShape());
		}
		else
		{
			for (const auto& shapeStorage : m_Shapes | std::views::values)
			{
				firstShape = static_cast<JPH::Shape*>(shapeStorage[0]->GetNativeShape());
				break;
			}
		}

		if (firstShape == nullptr)
		{
			AL_CORE_INFO_TAG("Physics", "Failed to create static PhysicsBody, no collision shape provided!");
			m_Shapes.clear();
			return;
		}

		JPH::BodyCreationSettings bodySettings(
			firstShape,
			JoltUtils::ToJoltVector(worldTransform.Translation),
			JoltUtils::ToJoltQuat(worldTransform.GetRotation()),
			JPH::EMotionType::Static,
			rigidBodyComponent.LayerID
		);
		bodySettings.mIsSensor = rigidBodyComponent.IsTrigger;
		bodySettings.mAllowDynamicOrKinematic = rigidBodyComponent.EnableDynamicTypeChange;

		JPH::Body* body = bodyInterface.CreateBody(bodySettings);

		if (body == nullptr)
		{
			AL_CORE_ERROR_TAG("Physics", "Failed to create PhysicsBody! This means we don't have enough space to store more RigidBodies!");
			return;
		}

		body->SetUserData(m_Entity.GetUUID());
		m_BodyID = body->GetID();
	}

	void JoltBody::CreateDynamicBody(JPH::BodyInterface& bodyInterface)
	{
		Ref<Scene> scene = Scene::GetScene(m_Entity.GetSceneUUID());
		AL_CORE_VERIFY(scene, "No scene active?");

		const TransformComponent worldTransform = scene->GetWorldSpaceTransform(m_Entity);
		auto& rigidBodyComponent = m_Entity.GetComponent<RigidBodyComponent>();

		CreateCollisionShapesForEntity(m_Entity);

		if (m_Shapes.empty()) return;

		JPH::Shape* firstShape = nullptr;

		if (m_Shapes.contains(ShapeType::CompoundShape))
		{
			firstShape = static_cast<JPH::Shape*>(m_Shapes.at(ShapeType::CompoundShape)[0]->GetNativeShape());
		}
		else if (m_Shapes.contains(ShapeType::MutableCompoundShape))
		{
			firstShape = static_cast<JPH::Shape*>(m_Shapes.at(ShapeType::MutableCompoundShape)[0]->GetNativeShape());
		}
		else
		{
			for (const auto& shapeStorage : m_Shapes | std::views::values)
			{
				firstShape = static_cast<JPH::Shape*>(shapeStorage[0]->GetNativeShape());
				break;
			}
		}

		if (firstShape == nullptr)
		{
			AL_CORE_INFO_TAG("Physics", "Failed to create dynamic PhysicsBody, no collision shape provided!");
			m_Shapes.clear();
			return;
		}

		if (!PhysicsLayerManager::IsLayerValid(rigidBodyComponent.LayerID))
		{
			rigidBodyComponent.LayerID = 0; // Use the default layer
			AL_CONSOLE_LOG_WARN("Entity '{}' has a RigidBodyComponent with an invalid layer set! Using the Default layer.", m_Entity.Name());
		}

		JPH::BodyCreationSettings bodySettings(
			firstShape,
			JoltUtils::ToJoltVector(worldTransform.Translation),
			JoltUtils::ToJoltQuat(worldTransform.GetRotation()),
			rigidBodyComponent.IsKinematic ? JPH::EMotionType::Kinematic : JPH::EMotionType::Dynamic,
			rigidBodyComponent.LayerID
		);
		bodySettings.mLinearDamping = rigidBodyComponent.LinearDrag;
		bodySettings.mAngularDamping = rigidBodyComponent.AngularDrag;
		bodySettings.mIsSensor = rigidBodyComponent.IsTrigger;
		bodySettings.mGravityFactor = rigidBodyComponent.DisableGravity ? 0.0f : 1.0f;
		bodySettings.mLinearVelocity = JoltUtils::ToJoltVector(rigidBodyComponent.InitialLinearVelocity);
		bodySettings.mAngularVelocity = JoltUtils::ToJoltVector(rigidBodyComponent.InitialAngularVelocity);
		bodySettings.mMaxLinearVelocity = rigidBodyComponent.MaxLinearVelocity;
		bodySettings.mMaxAngularVelocity = rigidBodyComponent.MaxAngularVelocity;
		bodySettings.mMotionQuality = JoltUtils::ToJoltMotionQuality(rigidBodyComponent.CollisionDetection);

		JPH::Body* body = bodyInterface.CreateBody(bodySettings);
		if (body == nullptr)
		{
			AL_CORE_ERROR_TAG("Physics", "Failed to create PhysicsBody! This means we don't have enough space to store more RigidBodies!");
			return;
		}

		body->SetUserData(m_Entity.GetUUID());
		m_BodyID = body->GetID();

		// Only create the constraint if it's actually needed
		if (rigidBodyComponent.LockedAxes != EActorAxis::None)
		{
			CreateAxisLockConstraint(*body);
		}
	}

	void JoltBody::TryMoveKinematic(float deltaTime)
	{
		const JPH::BodyLockWrite bodyLock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(bodyLock.Succeeded());

		JPH::Body& body = bodyLock.GetBody();

		if (body.GetMotionType() != JPH::EMotionType::Kinematic) return;

		body.MoveKinematic(JoltUtils::ToJoltVector(m_KinematicTargetPosition), JoltUtils::ToJoltQuat(m_KinematicTargetRotation), deltaTime);
	}

	void JoltBody::CreateAxisLockConstraint(JPH::Body& body)
	{
		JPH::SixDOFConstraintSettings constraintSettings;
		constraintSettings.mPosition1 = constraintSettings.mPosition2 = body.GetCenterOfMassPosition();

		if ((m_LockedAxes & EActorAxis::TranslationX) != 0)
		{
			constraintSettings.MakeFixedAxis(JPH::SixDOFConstraintSettings::TranslationX);
		}

		if ((m_LockedAxes & EActorAxis::TranslationY) != 0)
		{
			constraintSettings.MakeFixedAxis(JPH::SixDOFConstraintSettings::TranslationY);
		}

		if ((m_LockedAxes & EActorAxis::TranslationZ) != 0)
		{
			constraintSettings.MakeFixedAxis(JPH::SixDOFConstraintSettings::TranslationZ);
		}

		if ((m_LockedAxes & EActorAxis::RotationX) != 0)
		{
			constraintSettings.MakeFixedAxis(JPH::SixDOFConstraintSettings::RotationX);
		}

		if ((m_LockedAxes & EActorAxis::RotationY) != 0)
		{
			constraintSettings.MakeFixedAxis(JPH::SixDOFConstraintSettings::RotationY);
		}

		if ((m_LockedAxes & EActorAxis::RotationZ) != 0)
		{
			constraintSettings.MakeFixedAxis(JPH::SixDOFConstraintSettings::RotationZ);
		}

		m_AxisLockConstraint = static_cast<JPH::SixDOFConstraint*>(constraintSettings.Create(JPH::Body::sFixedToWorld, body));

		JoltScene::GetJoltSystem().AddConstraint(m_AxisLockConstraint);
	}

	void JoltBody::Release()
	{
		const JPH::BodyLockWrite lock(JoltScene::GetBodyLockInterface(), m_BodyID);
		AL_CORE_VERIFY(lock.Succeeded());
		const auto& body = lock.GetBody();

		if (m_AxisLockConstraint != nullptr)
		{
			JoltScene::GetJoltSystem().RemoveConstraint(m_AxisLockConstraint);
			m_AxisLockConstraint = nullptr;
		}

		if (body.IsInBroadPhase())
		{
			JoltScene::GetBodyInterface(false).RemoveBody(m_BodyID);
		}
		else
		{
			JoltScene::GetBodyInterface(false).DeactivateBody(m_BodyID);
		}

		m_Shapes.clear();
		JoltScene::GetBodyInterface(false).DestroyBody(m_BodyID);
	}
}
