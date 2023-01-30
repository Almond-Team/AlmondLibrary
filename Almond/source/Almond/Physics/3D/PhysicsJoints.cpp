#include "alpch.h"
#include "PhysicsJoints.h"

#include "PhysicsScene.h"
#include "PhysXInternal.h"

#include <PhysX/extensions/PxFixedJoint.h>

namespace Almond
{
	JointBase::JointBase(Entity entity, Entity connectedEntity, JointType type)
		: m_Entity(entity), m_ConnectedEntity(connectedEntity), m_Type(type)
	{
		AL_CORE_VERIFY(entity.HasComponent<RigidBodyComponent>() || connectedEntity.HasComponent<RigidBodyComponent>());
	}

	void JointBase::SetConnectedEntity(Entity other)
	{
		AL_CORE_VERIFY(m_Joint);

		m_ConnectedEntity = other;

		OnConnectedEntityChanged(other);

		auto physicsScene = Scene::GetScene(m_Entity.GetSceneUUID())->GetPhysicsScene();

		auto& actor0 = physicsScene->GetActor(m_Entity)->GetPhysXActor();
		auto& actor1 = physicsScene->GetActor(other)->GetPhysXActor();

		const physx::PxTransform localFrame0 = GetLocalFrame(actor0);
		const physx::PxTransform localFrame1 = GetLocalFrame(actor1);

		m_Joint->setActors(&actor1, &actor0);
		m_Joint->setLocalPose(physx::PxJointActorIndex::eACTOR0, localFrame1);
		m_Joint->setLocalPose(physx::PxJointActorIndex::eACTOR1, localFrame0);
	}

	void JointBase::GetBreakForceAndTorque(float& breakForce, float& breakTorque) const
	{
		AL_CORE_VERIFY(m_Joint);
		m_Joint->getBreakForce(breakForce, breakTorque);
	}

	void JointBase::SetBreakForceAndTorque(float breakForce, float breakTorque)
	{
		AL_CORE_VERIFY(m_Joint);
		m_Joint->setBreakForce(breakForce, breakTorque);
	}

	bool JointBase::IsBroken() const
	{
		AL_CORE_VERIFY(m_Joint);
		return m_Joint->getConstraintFlags() & physx::PxConstraintFlag::eBROKEN;
	}

	void JointBase::Break()
	{
		AL_CORE_VERIFY(m_Joint);
		m_Joint->setConstraintFlag(physx::PxConstraintFlag::eBROKEN, true);
	}

	bool JointBase::IsPreProcessingEnabled() const
	{
		AL_CORE_VERIFY(m_Joint);
		return !(m_Joint->getConstraintFlags() & physx::PxConstraintFlag::eDISABLE_PREPROCESSING);
	}

	void JointBase::SetPreProcessingEnabled(bool enabled)
	{
		AL_CORE_VERIFY(m_Joint);
		m_Joint->setConstraintFlag(physx::PxConstraintFlag::eDISABLE_PREPROCESSING, !enabled);
	}

	bool JointBase::IsCollisionEnabled() const
	{
		AL_CORE_VERIFY(m_Joint);
		return m_Joint->getConstraintFlags() & physx::PxConstraintFlag::eCOLLISION_ENABLED;
	}

	void JointBase::SetCollisionEnabled(bool enabled)
	{
		AL_CORE_VERIFY(m_Joint);
		m_Joint->setConstraintFlag(physx::PxConstraintFlag::eCOLLISION_ENABLED, enabled);
	}

	void JointBase::PostSimulation()
	{
		physx::PxVec3 linear(0.0f), angular(0.0f);
		m_Joint->getConstraint()->getForce(linear, angular);
		m_LastReportedLinearForce = PhysXUtils::FromPhysXVector(linear);
		m_LastReportedAngularForce = PhysXUtils::FromPhysXVector(angular);
	}

	physx::PxTransform JointBase::GetLocalFrame(const physx::PxRigidActor& attachActor)
	{
		auto scene = Scene::GetScene(m_Entity.GetSceneUUID());

		const auto& worldTransform = scene->GetWorldSpaceTransform(m_Entity);

		const glm::quat rotationQuat = glm::quat(worldTransform.Rotation);
		const glm::vec3 globalNormal = rotationQuat * glm::vec3(0.0f, 0.0f, -1.0f);
		const glm::vec3 globalAxis = rotationQuat * glm::vec3(0.0f, 1.0f, 0.0f);

		const physx::PxVec3 localAnchor = attachActor.getGlobalPose().transformInv(PhysXUtils::ToPhysXVector(worldTransform.Translation));
		const physx::PxVec3 localNormal = attachActor.getGlobalPose().rotateInv(PhysXUtils::ToPhysXVector(globalNormal));
		const physx::PxVec3 localAxis = attachActor.getGlobalPose().rotateInv(PhysXUtils::ToPhysXVector(globalAxis));

		const physx::PxMat33 rot(localAxis, localNormal, localAxis.cross(localNormal));
		physx::PxTransform localFrame;
		localFrame.p = localAnchor;
		localFrame.q = physx::PxQuat(rot);
		localFrame.q.normalize();

		return localFrame;
	}

	void JointBase::Release()
	{
		if (m_Joint != nullptr)
		{
			m_Joint->release();
			m_Joint = nullptr;
		}
	}

	FixedJoint::FixedJoint(Entity entity, Entity connectedEntity)
		: JointBase(entity, connectedEntity, JointType::Fixed)
	{
		auto physicsScene = Scene::GetScene(entity.GetSceneUUID())->GetPhysicsScene();

		const auto& fixedJointComponent = entity.GetComponent<FixedJointComponent>();
		AL_CORE_VERIFY(connectedEntity.GetUUID() == fixedJointComponent.ConnectedEntity);

		auto& actor0 = physicsScene->GetActor(entity)->GetPhysXActor();
		auto& actor1 = physicsScene->GetActor(connectedEntity)->GetPhysXActor();

		const physx::PxTransform localFrame0 = GetLocalFrame(actor0);
		const physx::PxTransform localFrame1 = GetLocalFrame(actor1);

		m_Joint = physx::PxFixedJointCreate(PhysXInternal::GetPhysXSDK(), &actor1, localFrame1, &actor0, localFrame0);
		AL_CORE_ASSERT(m_Joint, "Failed to create FixedJoint!");

		if (fixedJointComponent.IsBreakable)
		{
			m_Joint->setBreakForce(fixedJointComponent.BreakForce, fixedJointComponent.BreakTorque);
		}
		else
		{
			m_Joint->setBreakForce(std::numeric_limits<float>::max(), std::numeric_limits<float>::max());
		}

		m_Joint->setConstraintFlag(physx::PxConstraintFlag::eCOLLISION_ENABLED, fixedJointComponent.EnableCollision);
		m_Joint->setConstraintFlag(physx::PxConstraintFlag::eDISABLE_PREPROCESSING, !fixedJointComponent.EnablePreProcessing);
		m_Joint->userData = this;
	}

	FixedJoint::~FixedJoint()
	{
	}

	void FixedJoint::OnConnectedEntityChanged(Entity other)
	{
		auto& fixedJointComponent = m_Entity.GetComponent<FixedJointComponent>();
		fixedJointComponent.ConnectedEntity = m_ConnectedEntity.GetUUID();
	}

	bool FixedJoint::IsBreakable() const
	{
		AL_CORE_VERIFY(m_Joint);
		const auto& fixedJointComponent = m_Entity.GetComponent<FixedJointComponent>();
		return fixedJointComponent.IsBreakable;
	}
}