#include "alpch.h"
#include "PhysicsScene.h"
#include "PhysicsSystem.h"
#include "Almond/Asset/AssetManager.h"

#include "Almond/ImGui/ImGui.h"
#include "Almond/Debug/Profiler.h"

#include <glm/glm.hpp>

namespace Almond
{
	PhysicsScene::PhysicsScene(const Ref<Scene>& scene)
		: m_EntityScene(scene)
	{
		m_FixedTimeStep = PhysicsSystem::GetSettings().FixedTimestep;

		m_OverlapHitBuffer.reserve(s_OverlapHitBufferSize);

		if (PhysicsSystem::GetSettings().CaptureOnPlay)
		{
			PhysicsSystem::GetAPI()->GetCaptureManager()->BeginCapture();
		}
	}

	PhysicsScene::~PhysicsScene()
	{
		PhysicsSystem::GetAPI()->GetCaptureManager()->EndCapture();

		m_EntityScene = nullptr;
	}

	Ref<PhysicsBody> PhysicsScene::GetEntityBodyByID(UUID entityID) const
	{
		if (const auto iter = m_RigidBodies.find(entityID); iter != m_RigidBodies.end()) return iter->second;

		return nullptr;
	}

	Ref<CharacterController> PhysicsScene::GetCharacterController(UUID entityID) const
	{
		if (const auto iter = m_CharacterControllers.find(entityID); iter != m_CharacterControllers.end()) return iter->second;

		return nullptr;
	}

	void PhysicsScene::AddRadialImpulse(const glm::vec3& origin, float radius, float strength, EFalloffMode falloff, bool velocityChange)
	{
		SphereOverlapInfo sphereOverlapInfo;
		sphereOverlapInfo.Origin = origin;
		sphereOverlapInfo.Radius = radius;

		SceneQueryHit* hitActors;
		const int32_t hitCount = OverlapShape(&sphereOverlapInfo, &hitActors);

		if (hitCount == 0) return;

		for (int32_t i = 0; i < hitCount; i++)
		{
			auto entityBody = GetEntityBodyByID(hitActors[i].HitEntity);

			if (!entityBody || !entityBody->IsDynamic()) continue;

			entityBody->AddRadialImpulse(origin, radius, strength, falloff, velocityChange);
		}
	}

	void PhysicsScene::OnContactEvent(ContactType type, Entity entityA, Entity entityB)
	{
		size_t index = m_NextContactEventIndex.load();

		if (index == MaxContactEvents)
		{
			m_NextContactEventIndex = 0;
			index = 0;
		}

		auto& contactEvent = m_ContactEvents[index];
		contactEvent.Type = type;
		contactEvent.EntityA = entityA.GetUUID();
		contactEvent.EntityB = entityB.GetUUID();

		++m_NextContactEventIndex;
	}

	void PhysicsScene::SubStepStrategy(float ts)
	{
		AL_PROFILE_SCOPE_DYNAMIC("PhysicsSystem::SubStepStrategy");

		if (m_Accumulator > m_FixedTimeStep)
		{
			m_Accumulator = 0.0f;
		}

		m_Accumulator += ts;
		if (m_Accumulator < m_FixedTimeStep)
		{
			m_CollisionSteps = 0;
			return;
		}

		m_CollisionSteps = static_cast<uint32_t>(m_Accumulator / m_FixedTimeStep);
		m_Accumulator -= static_cast<float>(m_CollisionSteps) * m_FixedTimeStep;
	}

	void PhysicsScene::PreSimulate(float ts)
	{
		AL_PROFILE_FUNC("PhysicsScene::PreSimulate");

		SubStepStrategy(ts);

		// Synchronize bodies that requested it explicitly
		for (auto body : m_BodiesScheduledForSync)
		{
			if (!body.IsValid()) continue;

			SynchronizeBodyTransform(body);
		}

		m_BodiesScheduledForSync.clear();
	}

	void PhysicsScene::PostSimulate()
	{
		AL_PROFILE_FUNC("PhysicsScene::PostSimulate");

		PhysicsSystem::GetAPI()->GetCaptureManager()->CaptureFrame();

		{
			const size_t eventCount = m_NextContactEventIndex.load();
			for (size_t i = 0; i < eventCount; i++)
			{
				const auto& contactEvent = m_ContactEvents[i];
				const Entity entityA = m_EntityScene->TryGetEntityWithUUID(contactEvent.EntityA);
				const Entity entityB = m_EntityScene->TryGetEntityWithUUID(contactEvent.EntityB);

				if (!entityA || !entityB)
					continue;

				switch (contactEvent.Type)
				{
					case ContactType::CollisionBegin:
					{
						break;
					}
					case ContactType::CollisionEnd:
					{
						break;
					}
					case ContactType::TriggerBegin:
					{
						break;
					}
					case ContactType::TriggerEnd:
					{
						break;
					}
				}

				--m_NextContactEventIndex;
			}
		}
	}

	void PhysicsScene::CreateRigidBodies()
	{
		std::vector<UUID> compoundedEntities;

		// Create CompoundColliderComponent for entities that have a MeshColliderComponent with a CollisionComplexity of Default
		// We do this because we have two mesh shapes generated, one convex and one triangle, the convex shape is used for simulation
		// and the triangle shape is used for scene queries (e.g raycasts)
		{
			const auto view = m_EntityScene->GetAllEntitiesWith<MeshColliderComponent>();
			for (auto enttID : view)
			{
				Entity entity = { enttID, m_EntityScene.Raw() };

				if (entity.HasComponent<CompoundColliderComponent>()) continue;

				const auto& meshColliderComponent = view.get<MeshColliderComponent>(enttID);
				if (meshColliderComponent.CollisionComplexity == ECollisionComplexity::Default)
				{
					auto& compoundColliderComponent = entity.AddComponent<CompoundColliderComponent>();
					compoundColliderComponent.IncludeStaticChildColliders = false;
					compoundColliderComponent.IsImmutable = true;
					compoundColliderComponent.CompoundedColliderEntities.push_back(entity.GetUUID());
				}
			}
		}

		{
			const auto view = m_EntityScene->GetAllEntitiesWith<CompoundColliderComponent>();
			for (auto enttID : view)
			{
				Entity entity = { enttID, m_EntityScene.Raw() };
				const auto& compoundColliderComponent = entity.GetComponent<CompoundColliderComponent>();
				for (auto entityID : compoundColliderComponent.CompoundedColliderEntities)
				{
					compoundedEntities.push_back(entityID);
				}
			}
		}

		// Add RigidBodyComponent's for entities that have don't have a RigidBodyComponent but have colliders
		{
			const auto view = m_EntityScene->GetAllEntitiesWith<TransformComponent>();
			for (auto enttID : view)
			{
				Entity entity = { enttID, m_EntityScene.Raw() };

				if (entity.HasComponent<RigidBodyComponent>()) continue;

				if (!entity.HasAny<BoxColliderComponent, SphereColliderComponent, CapsuleColliderComponent, MeshColliderComponent>()) continue;

				auto found = std::ranges::find_if(compoundedEntities, [&entity](const auto& entityID)
				{
					return entityID == entity.GetUUID();
				});

				if (found != compoundedEntities.end() && !entity.HasComponent<CompoundColliderComponent>()) continue;

				auto& rigidBodyComponent = entity.AddComponent<RigidBodyComponent>();
				rigidBodyComponent.BodyType = EBodyType::Static;
			}
		}

		// Create RigidBodies for entities that have an explicit RigidBodyComponent
		{
			const auto view = m_EntityScene->GetAllEntitiesWith<RigidBodyComponent>();
			for (const auto enttID : view)
			{
				Entity entity = { enttID, m_EntityScene.Raw() };

				auto found = std::ranges::find_if(compoundedEntities, [&entity](const auto& entityID)
				{
					return entityID == entity.GetUUID();
				});

				if (found != compoundedEntities.end() && !entity.HasComponent<CompoundColliderComponent>()) continue;

				CreateBody(entity, BodyAddType::AddImmediate);
			}
		}
	}

	void PhysicsScene::CreateCharacterControllers()
	{
		const auto view = m_EntityScene->GetAllEntitiesWith<CharacterControllerComponent>();

		for (const auto enttID : view)
		{
			const Entity entity = { enttID, m_EntityScene.Raw() };
			CreateCharacterController(entity);
		}
	}
}
