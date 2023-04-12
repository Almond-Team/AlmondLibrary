#include "alpch.h"
#include "Scene.h"

#include "Entity.h"
#include "Components.h"

#include "Almond/Core/Application.h"

#include "Almond/Renderer/SceneRenderer.h"

#include "Almond/Asset/AssetManager.h"

#include "Almond/Renderer/Renderer2D.h"
#include "Almond/Physics/PhysicsSystem.h"
#include "Almond/Physics/PhysicsScene.h"
#include "Almond/Audio/AudioEngine.h"
#include "Almond/Audio/AudioComponent.h"

#include "Almond/Math/Math.h"
#include "Almond/Renderer/Renderer.h"
#include "Almond/Renderer/SceneRenderer.h"

#include "Almond/Editor/SelectionManager.h"

#include "Almond/Debug/Profiler.h"

#include "SceneSerializer.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <ranges>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <assimp/scene.h>

#include "Almond/Physics/CharacterController.h"

namespace Almond
{
	std::unordered_map<UUID, Scene*> s_ActiveScenes;

	struct SceneComponent
	{
		UUID SceneID;
	};

	struct PhysicsSceneComponent
	{
		Ref<PhysicsScene> PhysicsWorld = nullptr;
	};

	namespace Utils
	{
		glm::mat4 Mat4FromAIMatrix4x4(const aiMatrix4x4& matrix);
	}

	// If this function becomes needed outside of Scene.cpp, then consider moving it to be a a constructor for AudioTransform.
	// That would couple Audio.h to Comopnents.h though, which is why I haven't done it that way.
	Audio::Transform GetAudioTransform(const TransformComponent& transformComponent)
	{
		auto rotation = transformComponent.GetRotation();
		return {
			transformComponent.Translation,
			rotation * glm::vec3(0.0f, 0.0f, -1.0f) /* orientation */,
			rotation * glm::vec3(0.0f, 1.0f, 0.0f)  /* up */
		};
	}

	Scene::Scene(const std::string& name, bool isEditorScene, bool initialize)
		: m_Name(name), m_IsEditorScene(isEditorScene)
	{
		m_SceneEntity = m_Registry.create();
		m_Registry.emplace<SceneComponent>(m_SceneEntity, m_SceneID);
		s_ActiveScenes[m_SceneID] = this;

		if (!initialize) return;

		// This might not be the the best way, but Audio Engine needs to keep track of all audio component
		// to have an easy way to lookup a component associated with active sound.
		m_Registry.on_construct<AudioComponent>().connect<&Scene::OnAudioComponentConstruct>(this);
		m_Registry.on_destroy<AudioComponent>().connect<&Scene::OnAudioComponentDestroy>(this);

		m_Registry.on_construct<MeshColliderComponent>().connect<&Scene::OnMeshColliderComponentConstruct>(this);
		m_Registry.on_destroy<MeshColliderComponent>().connect<&Scene::OnMeshColliderComponentDestroy>(this);

		Init();
	}

	Scene::~Scene()
	{
		// Clear the registry so that all callbacks are called
		m_Registry.clear();

		m_Registry.on_construct<AudioComponent>().disconnect();
		m_Registry.on_destroy<AudioComponent>().disconnect();

		m_Registry.on_construct<MeshColliderComponent>().disconnect();
		m_Registry.on_destroy<MeshColliderComponent>().disconnect();

		s_ActiveScenes.erase(m_SceneID);
		MiniAudioEngine::OnSceneDestruct(m_SceneID);
	}

	void Scene::Init()
	{
	}

	// Merge OnUpdate/Render into one function?
	void Scene::OnUpdateRuntime(Timestep ts)
	{
		AL_PROFILE_FUNC()

		auto physicsScene = GetPhysicsScene();

		if (m_ShouldSimulate)
		{
			physicsScene->Simulate(ts);

			if (m_IsPlaying)
			{
				// AL_PROFILE_FUNC("Scene::OnUpdate - C# OnUpdate")
				//
				// for (const auto& [entityID, entityInstance] : ScriptEngine::GetEntityInstances())
				// {
				// 	if (m_EntityIDMap.find(entityID) != m_EntityIDMap.end())
				// 	{
				// 		Entity entity = m_EntityIDMap.at(entityID);
				//
				// 		if (ScriptEngine::IsEntityInstantiated(entity))
				// 			ScriptEngine::CallMethod<float>(entityInstance, "OnUpdate", ts);
				// 	}
				//
				// }

				for (auto&& fn : m_PostUpdateQueue)
				{
					fn();
				}
				m_PostUpdateQueue.clear();
			}

			UpdateAnimation(ts, true);
		}

		{	//--- Update Audio Listener ---
			//=============================


			// TODO: should probably store active listener handle somewhere
			//		and subscribe to destroy and created events to update the handle?

			AL_PROFILE_FUNC("Scene::OnUpdate - Update Audio Listener")
			auto view = m_Registry.view<AudioListenerComponent>();
			Entity listener;
			for (auto entity : view)
			{
				Entity e = { entity, this };
				auto& listenerComponent = e.GetComponent<AudioListenerComponent>();
				if (listenerComponent.Active)
				{
					listener = e;
					auto transform = GetAudioTransform(GetWorldSpaceTransform(listener));
					MiniAudioEngine::Get().UpdateListenerPosition(transform);
					MiniAudioEngine::Get().UpdateListenerConeAttenuation(listenerComponent.ConeInnerAngleInRadians,
																		 listenerComponent.ConeOuterAngleInRadians,
																		 listenerComponent.ConeOuterGain);

					/*if (auto physicsActor = physicsScene->GetRigidBody(listener))
					{
						if (physicsActor->IsDynamic())
							MiniAudioEngine::Get().UpdateListenerVelocity(physicsActor->GetLinearVelocity());
					}*/
					break;
				}
			}

			// If listener wasn't found, fallback to using main camera as an active listener
			if (listener.m_EntityHandle == entt::null)
			{
				// listener = GetMainCameraEntity(); // TODO: Get listener as Editor Camera
				if (listener.m_EntityHandle != entt::null)
				{
					// If camera was changed or destroyed during Runtime, it might not have Listener Component (?)
					if (!listener.HasComponent<AudioListenerComponent>())
					{
						listener.AddComponent<AudioListenerComponent>();
					}

					auto transform = GetAudioTransform(GetWorldSpaceTransform(listener));
					MiniAudioEngine::Get().UpdateListenerPosition(transform);

					auto& listenerComponent = listener.GetComponent<AudioListenerComponent>();
					MiniAudioEngine::Get().UpdateListenerConeAttenuation(listenerComponent.ConeInnerAngleInRadians,
																		 listenerComponent.ConeOuterAngleInRadians,
																		 listenerComponent.ConeOuterGain);

					if (auto physicsActor = physicsScene->GetEntityBody(listener))
					{
						if (physicsActor->IsDynamic())
						{
							MiniAudioEngine::Get().UpdateListenerVelocity(physicsActor->GetLinearVelocity());
						}
					}
				}
			}
			//! If we don't have Main Camera in the scene, nor any user created Listeners,
			//! we won't be able to hear any sound!
			//! Unless there's a way to retrieve the editor's camera,
			//! which is not a part of this runtime scene.

			//? allow updating listener settings at runtime?
			//auto& audioListenerComponent = view.get(entity); 
		}

		{	//--- Update Audio Components ---
			//===============================

			AL_PROFILE_FUNC("Scene::OnUpdate - Update Audio Components")

			// 1. We need to handle entities that are no longer used by Audio Engine,
			// mainly the ones that were created for "fire and forge" audio events.
			const std::unordered_set<UUID> inactiveEntities = MiniAudioEngine::Get().GetInactiveEntities();
			for (const UUID entityID : inactiveEntities)
			{
				Entity entity = TryGetEntityWithUUID(entityID);
				if (entity == Entity{}) continue;

				const auto& audioComponent = entity.GetComponent<AudioComponent>();
				
				// AutoDestroy flag is only set for "one-shot" sounds
				if (audioComponent.bAutoDestroy)
				{
					DestroyEntity(entityID);
				}
			}

			auto view = m_Registry.view<AudioComponent>();

			std::vector<SoundSourceUpdateData> updateData;
			updateData.reserve(view.size());

			for (auto entity : view)
			{
				Entity e = { entity, this };
				auto& audioComponent = e.GetComponent<AudioComponent>();

				// 2. Update positions of associated sound sources
				auto transform = GetAudioTransform(GetWorldSpaceTransform(e));

				// 3. Update velocities of associated sound sources
				glm::vec3 velocity{ 0.0f, 0.0f, 0.0f };
				if (auto physicsActor = physicsScene->GetEntityBody(e))
				{
					if (physicsActor->IsDynamic())
					{
						velocity = physicsActor->GetLinearVelocity();
					}
				}

				updateData.emplace_back(SoundSourceUpdateData{ e.GetUUID(),
					transform,
					velocity,
					audioComponent.VolumeMultiplier,
					audioComponent.PitchMultiplier });
			}

			//--- Submit values to AudioEngine to update associated sound sources ---
			//-----------------------------------------------------------------------
			MiniAudioEngine::Get().SubmitSourceUpdateData(std::move(updateData));
		}
	}
	
	void Scene::OnUpdateEditor(Timestep ts)
	{
		AL_PROFILE_FUNC()
		UpdateAnimation(ts, false);
	}

	// TODO: Is this deprecated???
	 void Scene::OnRenderRuntime(Ref<SceneRenderer> renderer, Timestep ts, EditorCamera& editorCamera)
	 {
	 	AL_PROFILE_FUNC()
	
	 	/////////////////////////////////////////////////////////////////////
	 	// RENDER 3D SCENE
	 	/////////////////////////////////////////////////////////////////////
	
	 	glm::mat4 cameraViewMatrix = editorCamera.GetViewMatrix();
		editorCamera.SetViewportSize(m_ViewportWidth, m_ViewportHeight);
	
	 	// Process lights
		{
			m_LightEnvironment = LightEnvironment();
			// Directional Lights	
			{
				auto lights = m_Registry.group<DirectionalLightComponent>(entt::get<TransformComponent>);
				uint32_t directionalLightIndex = 0;
				for (auto entity : lights)
				{
					auto [transformComponent, lightComponent] = lights.get<TransformComponent, DirectionalLightComponent>(entity);
					glm::vec3 direction = -glm::normalize(glm::mat3(transformComponent.GetTransform()) * glm::vec3(1.0f));
					m_LightEnvironment.DirectionalLights[directionalLightIndex++] =
					{
						direction,
						lightComponent.Radiance,
						lightComponent.Intensity,
						lightComponent.ShadowAmount,
						lightComponent.CastShadows,
					};
				}
				// Point Lights
				{
					auto pointLights = m_Registry.group<PointLightComponent>(entt::get<TransformComponent>);
					m_LightEnvironment.PointLights.resize(pointLights.size());
					uint32_t pointLightIndex = 0;
					for (auto e : pointLights)
					{
						Entity entity(e, this);
						auto [transformComponent, lightComponent] = pointLights.get<TransformComponent, PointLightComponent>(e);
						auto transform = GetWorldSpaceTransform(entity);
						m_LightEnvironment.PointLights[pointLightIndex++] = {
							transform.Translation,
							lightComponent.Intensity,
							lightComponent.Radiance,
							lightComponent.MinRadius,
							lightComponent.Radius,
							lightComponent.Falloff,
							lightComponent.LightSize,
							lightComponent.CastsShadows,
						};
					}
				}
				// Spot Lights
				{
					auto spotLights = m_Registry.group<SpotLightComponent>(entt::get<TransformComponent>);
					m_LightEnvironment.SpotLights.resize(spotLights.size());
					uint32_t spotLightIndex = 0;
					for (auto e : spotLights)
					{
						Entity entity(e, this);
						auto [transformComponent, lightComponent] = spotLights.get<TransformComponent, SpotLightComponent>(e);
						auto transform = GetWorldSpaceTransform(entity);
						glm::vec3 direction = glm::normalize(glm::rotate(transform.GetRotation(), glm::vec3(1.0f, 0.0f, 0.0f)));

						m_LightEnvironment.SpotLights[spotLightIndex++] = {
							transform.Translation,
							lightComponent.Intensity,
							direction,
							lightComponent.AngleAttenuation,
							lightComponent.Radiance,
							lightComponent.Range,
							lightComponent.Angle,
							lightComponent.Falloff,
							lightComponent.SoftShadows,
							{},
							lightComponent.CastsShadows
						};
					}
				}
			}
		}

		// TODO: only one sky light at the moment!
		{
			auto lights = m_Registry.group<SkyLightComponent>(entt::get<TransformComponent>);

			for (auto entity : lights)
			{
				auto [transformComponent, skyLightComponent] = lights.get<TransformComponent, SkyLightComponent>(entity);
				if (!AssetManager::IsAssetHandleValid(skyLightComponent.SceneEnvironment) && skyLightComponent.DynamicSky)
				{
					Ref<TextureCube> preethamEnv = Renderer::CreatePreethamSky(skyLightComponent.TurbidityAzimuthInclination.x, skyLightComponent.TurbidityAzimuthInclination.y, skyLightComponent.TurbidityAzimuthInclination.z);
					skyLightComponent.SceneEnvironment = AssetManager::CreateMemoryOnlyAsset<Environment>(preethamEnv, preethamEnv);
				}
				
				m_Environment = AssetManager::GetAsset<Environment>(skyLightComponent.SceneEnvironment);
				m_EnvironmentIntensity = skyLightComponent.Intensity;
				m_SkyboxLod = skyLightComponent.Lod;
			}

			if (!m_Environment || lights.empty())
			{
				m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(), Renderer::GetBlackCubeTexture());
				m_EnvironmentIntensity = 0.0f;
				m_SkyboxLod = 1.0f;
			}
		}

		renderer->SetScene(this);
		renderer->BeginScene({ static_cast<Camera>(editorCamera), cameraViewMatrix, editorCamera.GetNearClip(), editorCamera.GetFarClip(), editorCamera.GetVerticalFOV() });

		// Render Static Meshes
		{
			auto group = m_Registry.group<StaticMeshComponent>(entt::get<TransformComponent>);
			for (auto entity : group)
			{
				AL_PROFILE_FUNC("Scene-SubmitStaticMesh")
				auto [transformComponent, staticMeshComponent] = group.get<TransformComponent, StaticMeshComponent>(entity);
				if (!staticMeshComponent.Visible) continue;

				if (AssetManager::IsAssetHandleValid(staticMeshComponent.StaticMesh))
				{
					Ref<StaticMesh> staticMesh = AssetManager::GetAsset<StaticMesh>(staticMeshComponent.StaticMesh);
					if (staticMesh && !staticMesh->IsFlagSet(AssetFlag::Missing))
					{
						Entity e = Entity(entity, this);
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e);
						renderer->SubmitStaticMesh(staticMesh, staticMeshComponent.MaterialTable, transform);
					}
				}
			}
		}

		// Render Dynamic Meshes
		{
			auto view = m_Registry.view<MeshComponent, TransformComponent>();
			for (auto entity : view)
			{
				AL_PROFILE_FUNC("Scene-SubmitDynamicMesh")
				auto [transformComponent, meshComponent] = view.get<TransformComponent, MeshComponent>(entity);
				if (!meshComponent.Visible) continue;

				if (AssetManager::IsAssetHandleValid(meshComponent.Mesh))
				{
					Ref<Mesh> mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh);
					if (mesh && !mesh->IsFlagSet(AssetFlag::Missing))
					{
						Entity e = Entity(entity, this);
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e);
						renderer->SubmitMesh(mesh, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform, GetModelSpaceBoneTransforms(meshComponent.BoneEntityIds, mesh));
					}
				}
			}
		}

		RenderPhysicsDebug(renderer, true);

		renderer->EndScene();
		/////////////////////////////////////////////////////////////////////
		// Render 2D
		if (renderer->GetFinalPassImage())
		{
			Ref<Renderer2D> renderer2D = renderer->GetRenderer2D();

			renderer2D->BeginScene(editorCamera.GetProjectionMatrix() * cameraViewMatrix, cameraViewMatrix);
			renderer2D->SetTargetRenderPass(renderer->GetExternalCompositeRenderPass());
			{
				auto view = m_Registry.view<TransformComponent, SpriteRendererComponent>();
				for (auto entity : view)
				{
					Entity e = Entity(entity, this);
					auto [transformComponent, spriteRendererComponent] = view.get<TransformComponent, SpriteRendererComponent>(entity);
					if (spriteRendererComponent.Texture)
					{
						if (AssetManager::IsAssetHandleValid(spriteRendererComponent.Texture))
						{
							Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(spriteRendererComponent.Texture);
							renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), texture, spriteRendererComponent.TilingFactor,
							spriteRendererComponent.Color, spriteRendererComponent.UVStart, spriteRendererComponent.UVEnd);
						}
					}
					else
					{
						renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), spriteRendererComponent.Color);
					}
				}
				auto group = m_Registry.group<TransformComponent>(entt::get<TextComponent>);
				for (auto entity : group)
				{
					auto [transformComponent, textComponent] = group.get<TransformComponent, TextComponent>(entity);
					Entity e = Entity(entity, this);
					auto font = Font::GetFontAssetForTextComponent(textComponent);
					renderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e), textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing, textComponent.Kerning);
				}
			}

			// Save line width
			float lineWidth = renderer2D->GetLineWidth();

			// Debug Renderer
			{
				Ref<DebugRenderer> debugRenderer = renderer->GetDebugRenderer();
				auto& renderQueue = debugRenderer->GetRenderQueue();
				for (auto&& func : renderQueue)
				{
					func(renderer2D);
				}

				debugRenderer->ClearRenderQueue();
			}
			
			renderer2D->EndScene();

			// Restore line width (in case it was changed)
			renderer2D->SetLineWidth(lineWidth);
		}
	 }

	void Scene::OnRenderEditor(Ref<SceneRenderer> renderer, Timestep ts, const EditorCamera& editorCamera)
	{
		AL_PROFILE_FUNC()

		/////////////////////////////////////////////////////////////////////
		// RENDER 3D SCENE
		/////////////////////////////////////////////////////////////////////

		// Lighting
		{
			m_LightEnvironment = LightEnvironment();
			//Directional Lights
			{
				auto dirLights = m_Registry.group<DirectionalLightComponent>(entt::get<TransformComponent>);
				uint32_t directionalLightIndex = 0;
				for (auto entity : dirLights)
				{
					if (directionalLightIndex >= LightEnvironment::MaxDirectionalLights) break;

					auto [transformComponent, lightComponent] = dirLights.get<TransformComponent, DirectionalLightComponent>(entity);
					glm::vec3 direction = -glm::normalize(glm::mat3(transformComponent.GetTransform()) * glm::vec3(1.0f));
					m_LightEnvironment.DirectionalLights[directionalLightIndex++] =
					{
						direction,
						lightComponent.Radiance,
						lightComponent.Intensity,
						lightComponent.ShadowAmount,
						lightComponent.CastShadows
					};
				}
			}
			// Point Lights
			{
				auto pointLights = m_Registry.group<PointLightComponent>(entt::get<TransformComponent>);
				m_LightEnvironment.PointLights.resize(pointLights.size());
				uint32_t pointLightIndex = 0;
				for (auto entity : pointLights)
				{
					auto [transformComponent, lightComponent] = pointLights.get<TransformComponent, PointLightComponent>(entity);
					auto transform = GetWorldSpaceTransform(Entity(entity, this));
					m_LightEnvironment.PointLights[pointLightIndex++] = {
						transform.Translation,
						lightComponent.Intensity,
						lightComponent.Radiance,
						lightComponent.MinRadius,
						lightComponent.Radius,
						lightComponent.Falloff,
						lightComponent.LightSize,
						lightComponent.CastsShadows,
					};

				}
			}
			// Spot Lights
			{
				auto spotLights = m_Registry.group<SpotLightComponent>(entt::get<TransformComponent>);
				m_LightEnvironment.SpotLights.resize(spotLights.size());
				uint32_t spotLightIndex = 0;
				for (auto e : spotLights)
				{
					Entity entity(e, this);
					auto [transformComponent, lightComponent] = spotLights.get<TransformComponent, SpotLightComponent>(e);
					auto transform = entity.HasComponent<RigidBodyComponent>() ? entity.Transform() : GetWorldSpaceTransform(entity);
					glm::vec3 direction = glm::normalize(glm::rotate(transform.GetRotation(), glm::vec3(1.0f, 0.0f, 0.0f)));

					m_LightEnvironment.SpotLights[spotLightIndex++] = {
						transform.Translation,
						lightComponent.Intensity,
						direction,
						lightComponent.AngleAttenuation,
						lightComponent.Radiance,
						lightComponent.Range,
						lightComponent.Angle,
						lightComponent.Falloff,
						lightComponent.SoftShadows,
						{},
						lightComponent.CastsShadows
					};
				}
			}
		}

		{
			auto lights = m_Registry.group<SkyLightComponent>(entt::get<TransformComponent>);

			for (auto entity : lights)
			{
				auto [transformComponent, skyLightComponent] = lights.get<TransformComponent, SkyLightComponent>(entity);

				if (!AssetManager::IsAssetHandleValid(skyLightComponent.SceneEnvironment) && skyLightComponent.DynamicSky)
				{
					Ref<TextureCube> preethamEnv = Renderer::CreatePreethamSky(skyLightComponent.TurbidityAzimuthInclination.x, skyLightComponent.TurbidityAzimuthInclination.y, skyLightComponent.TurbidityAzimuthInclination.z);
					skyLightComponent.SceneEnvironment = AssetManager::CreateMemoryOnlyAsset<Environment>(preethamEnv, preethamEnv);
				}

				m_Environment = AssetManager::GetAsset<Environment>(skyLightComponent.SceneEnvironment);
				m_EnvironmentIntensity = skyLightComponent.Intensity;
				m_SkyboxLod = skyLightComponent.Lod;
			}

			if (!m_Environment || lights.empty())
			{
				m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(), Renderer::GetBlackCubeTexture());
				m_EnvironmentIntensity = 0.0f;
				m_SkyboxLod = 1.0f;
			}
		}

		renderer->SetScene(this);
		renderer->BeginScene({ static_cast<Camera>(editorCamera), editorCamera.GetViewMatrix(), editorCamera.GetNearClip(), editorCamera.GetFarClip(), editorCamera.GetVerticalFOV() });

		// Render Static Meshes
		{
			auto group = m_Registry.group<StaticMeshComponent>(entt::get<TransformComponent>);
			for (auto entity : group)
			{
				auto [transformComponent, staticMeshComponent] = group.get<TransformComponent, StaticMeshComponent>(entity);
				if (!staticMeshComponent.Visible) continue;

				auto staticMesh = AssetManager::GetAsset<StaticMesh>(staticMeshComponent.StaticMesh);
				if (staticMesh && !staticMesh->IsFlagSet(AssetFlag::Missing))
				{
					Entity e = Entity(entity, this);
					glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

					if (SelectionManager::IsEntityOrAncestorSelected(e))
					{
						renderer->SubmitSelectedStaticMesh(staticMesh, staticMeshComponent.MaterialTable, transform);
					}
					else
					{
						renderer->SubmitStaticMesh(staticMesh, staticMeshComponent.MaterialTable, transform);
					}
				}
			}
		}

		// Render Dynamic Meshes
		{
			auto view = m_Registry.view<MeshComponent, TransformComponent>();
			for (auto entity : view)
			{
				auto [transformComponent, meshComponent] = view.get<TransformComponent, MeshComponent>(entity);
				if (!meshComponent.Visible) continue;

				auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh);
				if (mesh && !mesh->IsFlagSet(AssetFlag::Missing))
				{
					Entity e = Entity(entity, this);
					glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

					// TODO: Should we render (logically)
					if (SelectionManager::IsEntityOrAncestorSelected(e))
					{
						renderer->SubmitSelectedMesh(mesh, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform, GetModelSpaceBoneTransforms(meshComponent.BoneEntityIds, mesh));
					}
					else
					{
						renderer->SubmitMesh(mesh, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform, GetModelSpaceBoneTransforms(meshComponent.BoneEntityIds, mesh));
					}
				}
			}
		}

		RenderPhysicsDebug(renderer, false);

		renderer->EndScene();
		/////////////////////////////////////////////////////////////////////

		// TODO: workaround for Scene not being updated if SceneState is Edit (not Play), need to update audio listener position somewhere
		{
			const auto& camPosition = editorCamera.GetPosition();
			//? can't grab forward direction because of const qualifier, so have to convert manually here
			auto camDirection = glm::rotate(editorCamera.GetOrientation(), glm::vec3(0.0f, 0.0f, -1.0f));
			auto camUp = glm::rotate(editorCamera.GetOrientation(), glm::vec3(0.0f, 1.0f, 0.0f));
			Audio::Transform transform{ camPosition, camDirection, camUp };

			MiniAudioEngine::Get().UpdateListenerPosition(transform);

			//? allow updating listener settings at Runtime?
			//auto& audioListenerComponent = view.get(entity); 
		}


		{	//--- Update Audio Component (editor scene update) ---
			//====================================================

			// 1st We need to handle entities that are no longer used by Audio Engine,
			// mainly the ones that were created for "fire and forge" audio events.
			const std::unordered_set<UUID> inactiveEntities = MiniAudioEngine::Get().GetInactiveEntities();
			for (const UUID entityID : inactiveEntities)
			{
				Entity entity = TryGetEntityWithUUID(entityID);
				if (entity == Entity{}) continue;

				const auto& audioComponent = entity.GetComponent<AudioComponent>();

				// AutoDestroy flag is only set for "one-shot" sounds
				if (audioComponent.bAutoDestroy)
				{
					DestroyEntity(entityID);
				}
			}

			auto view = m_Registry.view<AudioComponent>();

			std::vector<Entity> deadEntities;

			std::vector<SoundSourceUpdateData> updateData;
			updateData.reserve(view.size());

			for (auto entity : view)
			{
				Entity e = { entity, this };
				auto& audioComponent = e.GetComponent<AudioComponent>();
				
				auto transform = GetAudioTransform(GetWorldSpaceTransform(e));

				glm::vec3 velocity{ 0.0f, 0.0f, 0.0f };
				updateData.emplace_back(SoundSourceUpdateData{ e.GetUUID(),
					transform,
					velocity,
					audioComponent.VolumeMultiplier,
					audioComponent.PitchMultiplier });
			}

			//--- Submit values to AudioEngine to update associated sound sources ---
			//-----------------------------------------------------------------------
			MiniAudioEngine::Get().SubmitSourceUpdateData(std::move(updateData));
		}

		// Render 2D
		if (renderer->GetFinalPassImage())
		{
			Ref<Renderer2D> renderer2D = renderer->GetRenderer2D();

			renderer2D->BeginScene(editorCamera.GetViewProjection(), editorCamera.GetViewMatrix());
			renderer2D->SetTargetRenderPass(renderer->GetExternalCompositeRenderPass());
			{
				auto view = m_Registry.view<TransformComponent, SpriteRendererComponent>();
				for (auto entity : view)
				{
					Entity e = Entity(entity, this);
					auto [transformComponent, spriteRendererComponent] = view.get<TransformComponent, SpriteRendererComponent>(entity);
					if (spriteRendererComponent.Texture)
					{
						if (AssetManager::IsAssetHandleValid(spriteRendererComponent.Texture))
						{
							Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(spriteRendererComponent.Texture);
							renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), texture, spriteRendererComponent.TilingFactor, spriteRendererComponent.Color, spriteRendererComponent.UVStart, spriteRendererComponent.UVEnd);
						}
					}
					else
					{
						renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), spriteRendererComponent.Color);
					}
				}
			}
			{
				auto group = m_Registry.group<TransformComponent>(entt::get<TextComponent>);
				for (auto entity : group)
				{
					auto [transformComponent, textComponent] = group.get<TransformComponent, TextComponent>(entity);
					Entity e = Entity(entity, this);
					auto font = Font::GetFontAssetForTextComponent(textComponent);
					renderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e), textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing, textComponent.Kerning);
				}
			}

			// Save line width
			float lineWidth = renderer2D->GetLineWidth();

			// Debug Renderer
			{
				Ref<DebugRenderer> debugRenderer = renderer->GetDebugRenderer();
				auto& renderQueue = debugRenderer->GetRenderQueue();
				for (auto&& func : renderQueue)
				{
					func(renderer2D);
				}

				debugRenderer->ClearRenderQueue();
			}
			
			renderer2D->EndScene();


			// Restore line width (in case it was changed)
			renderer2D->SetLineWidth(lineWidth);
		}
	}

	void Scene::OnRenderSimulation(Ref<SceneRenderer> renderer, Timestep ts, const EditorCamera& editorCamera)
	{
		AL_PROFILE_FUNC()

		/////////////////////////////////////////////////////////////////////
		// RENDER 3D SCENE
		/////////////////////////////////////////////////////////////////////

		// Lighting
		{
			m_LightEnvironment = LightEnvironment();
			//Directional Lights
			{
				auto dirLights = m_Registry.group<DirectionalLightComponent>(entt::get<TransformComponent>);
				uint32_t directionalLightIndex = 0;
				for (auto entity : dirLights)
				{
					auto [transformComponent, lightComponent] = dirLights.get<TransformComponent, DirectionalLightComponent>(entity);
					glm::vec3 direction = -glm::normalize(glm::mat3(transformComponent.GetTransform()) * glm::vec3(1.0f));
					m_LightEnvironment.DirectionalLights[directionalLightIndex++] =
					{
						direction,
						lightComponent.Radiance,
						lightComponent.Intensity,
						lightComponent.ShadowAmount,
						lightComponent.CastShadows
					};
				}
			}
			// Point Lights
			{
				auto pointLights = m_Registry.group<PointLightComponent>(entt::get<TransformComponent>);
				m_LightEnvironment.PointLights.resize(pointLights.size());
				uint32_t pointLightIndex = 0;
				for (auto e : pointLights)
				{
					Entity entity(e, this);
					auto [transformComponent, lightComponent] = pointLights.get<TransformComponent, PointLightComponent>(entity);
					auto transform = entity.HasComponent<RigidBodyComponent>() ? entity.Transform() : GetWorldSpaceTransform(entity);
					m_LightEnvironment.PointLights[pointLightIndex++] = {
						transform.Translation,
						lightComponent.Intensity,
						lightComponent.Radiance,
						lightComponent.MinRadius,
						lightComponent.Radius,
						lightComponent.Falloff,
						lightComponent.LightSize,
						lightComponent.CastsShadows,
					};

				}
			}
			// Spot Lights
			{
				auto spotLights = m_Registry.group<SpotLightComponent>(entt::get<TransformComponent>);
				m_LightEnvironment.SpotLights.resize(spotLights.size());
				uint32_t spotLightIndex = 0;
				for (auto e : spotLights)
				{
					Entity entity(e, this);
					auto [transformComponent, lightComponent] = spotLights.get<TransformComponent, SpotLightComponent>(e);
					auto transform = entity.HasComponent<RigidBodyComponent>() ? entity.Transform() : GetWorldSpaceTransform(entity);
					glm::vec3 direction = glm::normalize(glm::rotate(transform.GetRotation(), glm::vec3(1.0f, 0.0f, 0.0f)));

					m_LightEnvironment.SpotLights[spotLightIndex++] = {
						transform.Translation,
						lightComponent.Intensity,
						direction,
						lightComponent.AngleAttenuation,
						lightComponent.Radiance,
						lightComponent.Range,
						lightComponent.Angle,
						lightComponent.Falloff,
						lightComponent.SoftShadows,
						{},
						lightComponent.CastsShadows
					};
				}
			}
		}

		{
			auto lights = m_Registry.group<SkyLightComponent>(entt::get<TransformComponent>);
			if (lights.empty())
			{
				m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(), Renderer::GetBlackCubeTexture());
			}

			for (auto entity : lights)
			{
				auto [transformComponent, skyLightComponent] = lights.get<TransformComponent, SkyLightComponent>(entity);
				if (!AssetManager::IsAssetHandleValid(skyLightComponent.SceneEnvironment) && skyLightComponent.DynamicSky)
				{
					Ref<TextureCube> preethamEnv = Renderer::CreatePreethamSky(skyLightComponent.TurbidityAzimuthInclination.x, skyLightComponent.TurbidityAzimuthInclination.y, skyLightComponent.TurbidityAzimuthInclination.z);
					skyLightComponent.SceneEnvironment = AssetManager::CreateMemoryOnlyAsset<Environment>(preethamEnv, preethamEnv);
				}
				m_Environment = AssetManager::GetAsset<Environment>(skyLightComponent.SceneEnvironment);
				m_EnvironmentIntensity = skyLightComponent.Intensity;
				m_SkyboxLod = skyLightComponent.Lod;
			}

			if (!m_Environment)
			{
				m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(), Renderer::GetBlackCubeTexture());
				m_EnvironmentIntensity = 0.0f;
				m_SkyboxLod = 1.0f;
			}
		}

		auto group = m_Registry.group<MeshComponent>(entt::get<TransformComponent>);
		renderer->SetScene(this);
		renderer->BeginScene({ static_cast<Camera>(editorCamera), editorCamera.GetViewMatrix(), editorCamera.GetNearClip(), editorCamera.GetFarClip(), editorCamera.GetVerticalFOV() });

		// Render Static Meshes
		{
			auto group = m_Registry.group<StaticMeshComponent>(entt::get<TransformComponent>);
			for (auto entity : group)
			{
				auto [transformComponent, staticMeshComponent] = group.get<TransformComponent, StaticMeshComponent>(entity);
				if (!staticMeshComponent.Visible) continue;

				if (AssetManager::IsAssetHandleValid(staticMeshComponent.StaticMesh))
				{
					auto staticMesh = AssetManager::GetAsset<StaticMesh>(staticMeshComponent.StaticMesh);
					if (!staticMesh->IsFlagSet(AssetFlag::Missing))
					{
						Entity e = Entity(entity, this);
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

						if (SelectionManager::IsEntityOrAncestorSelected(e))
						{
							renderer->SubmitSelectedStaticMesh(staticMesh, staticMeshComponent.MaterialTable, transform);
						}
						else
						{
							renderer->SubmitStaticMesh(staticMesh, staticMeshComponent.MaterialTable, transform);
						}
					}
				}
			}
		}

		// Render Dynamic Meshes
		{
			auto view = m_Registry.view<MeshComponent, TransformComponent>();
			for (auto entity : view)
			{
				auto [transformComponent, meshComponent] = view.get<TransformComponent, MeshComponent>(entity);
				if (!meshComponent.Visible) continue;

				if (AssetManager::IsAssetHandleValid(meshComponent.Mesh))
				{
					auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh);
					if (mesh && !mesh->IsFlagSet(AssetFlag::Missing))
					{
						Entity e = Entity(entity, this);
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

						if (SelectionManager::IsEntityOrAncestorSelected(e))
						{
							renderer->SubmitSelectedMesh(mesh, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform, GetModelSpaceBoneTransforms(meshComponent.BoneEntityIds, mesh));
						}
						else
						{
							renderer->SubmitMesh(mesh, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform, GetModelSpaceBoneTransforms(meshComponent.BoneEntityIds, mesh));
						}
					}
				}
			}
		}

		RenderPhysicsDebug(renderer, true);

		renderer->EndScene();

		// Render 2D
		if (renderer->GetFinalPassImage())
		{
			Ref<Renderer2D> renderer2D = renderer->GetRenderer2D();

			renderer2D->BeginScene(editorCamera.GetViewProjection(), editorCamera.GetViewMatrix());
			renderer2D->SetTargetRenderPass(renderer->GetExternalCompositeRenderPass());
			{
				auto view = m_Registry.view<TransformComponent, SpriteRendererComponent>();
				for (auto entity : view)
				{
					Entity e = Entity(entity, this);
					auto [transformComponent, spriteRendererComponent] = view.get<TransformComponent, SpriteRendererComponent>(entity);
					if (spriteRendererComponent.Texture)
					{
						if (AssetManager::IsAssetHandleValid(spriteRendererComponent.Texture))
						{
							Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(spriteRendererComponent.Texture);
							renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), texture, spriteRendererComponent.TilingFactor, spriteRendererComponent.Color, spriteRendererComponent.UVStart, spriteRendererComponent.UVEnd);
						}
					}
					else
					{
						renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), spriteRendererComponent.Color);
					}
				}
			}
			{
				auto view = m_Registry.view<TransformComponent, TextComponent>();
				for (auto entity : view)
				{
					auto [transformComponent, textComponent] = view.get<TransformComponent, TextComponent>(entity);
					Entity e = Entity(entity, this);
					auto font = Font::GetFontAssetForTextComponent(textComponent);
					renderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e), textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing, textComponent.Kerning);
				}
			}
			
			renderer2D->EndScene();
		}
	}

	void Scene::RenderPhysicsDebug(Ref<SceneRenderer> renderer, bool runtime)
	{
		if (!renderer->GetOptions().ShowPhysicsColliders) return;

		SceneRendererOptions::PhysicsColliderView colliderView = renderer->GetOptions().PhysicsColliderMode;

		if (colliderView == SceneRendererOptions::PhysicsColliderView::SelectedEntity)
		{
			if (SelectionManager::GetSelectionCount(SelectionContext::Scene) == 0) return;

			for (const auto& entityID : SelectionManager::GetSelections(SelectionContext::Scene))
			{
				Entity entity = GetEntityWithUUID(entityID);

				if (entity.HasComponent<BoxColliderComponent>())
				{
					Ref<StaticMesh> boxDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetBoxDebugMesh());
					glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
					const auto& collider = entity.GetComponent<BoxColliderComponent>();
					glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), collider.HalfSize * 2.0f);
					renderer->SubmitPhysicsStaticDebugMesh(boxDebugMesh, transform * colliderTransform);
				}

				if (entity.HasComponent<SphereColliderComponent>())
				{
					Ref<StaticMesh> sphereDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetSphereDebugMesh());
					glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
					const auto& collider = entity.GetComponent<SphereColliderComponent>();
					glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), glm::vec3(collider.Radius * 2.0f));
					renderer->SubmitPhysicsStaticDebugMesh(sphereDebugMesh, transform * colliderTransform);
				}

				if (entity.HasComponent<CapsuleColliderComponent>())
				{
					Ref<StaticMesh> capsuleDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetCapsuleDebugMesh());
					glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
					const auto& collider = entity.GetComponent<CapsuleColliderComponent>();
					glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), glm::vec3(collider.Radius * 2.0f, collider.HalfHeight * 2.0f, collider.Radius * 2.0f));
					renderer->SubmitPhysicsStaticDebugMesh(capsuleDebugMesh, transform * colliderTransform);
				}

				if (entity.HasComponent<MeshColliderComponent>())
				{
					glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
					const auto& collider = entity.GetComponent<MeshColliderComponent>();

					Ref<MeshColliderAsset> colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(collider.ColliderAsset);
					if (!colliderAsset) return;

					Ref<Mesh> simpleDebugMesh = PhysicsSystem::GetMeshCache().GetDebugMesh(colliderAsset);
					if (simpleDebugMesh && colliderAsset->CollisionComplexity != ECollisionComplexity::UseComplexAsSimple)
					{
						renderer->SubmitPhysicsDebugMesh(simpleDebugMesh, collider.SubmeshIndex, transform);
					}

					Ref<StaticMesh> complexDebugMesh = PhysicsSystem::GetMeshCache().GetDebugStaticMesh(colliderAsset);
					if (complexDebugMesh && colliderAsset->CollisionComplexity != ECollisionComplexity::UseSimpleAsComplex)
					{
						renderer->SubmitPhysicsStaticDebugMesh(complexDebugMesh, transform, false);
					}
				}

				
			}
		}
		else
		{
			{
				auto view = m_Registry.view<BoxColliderComponent>();
				Ref<StaticMesh> boxDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetBoxDebugMesh());
				for (auto entity : view)
				{
					Entity e = { entity, this };
					glm::mat4 transform = GetWorldSpaceTransformMatrix(e);
					const auto& collider = e.GetComponent<BoxColliderComponent>();
					glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), collider.HalfSize * 2.0f);
					renderer->SubmitPhysicsStaticDebugMesh(boxDebugMesh, transform * colliderTransform);
				}
			}

			{
				auto view = m_Registry.view<SphereColliderComponent>();
				Ref<StaticMesh> sphereDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetSphereDebugMesh());
				for (auto entity : view)
				{
					Entity e = { entity, this };
					glm::mat4 transform = GetWorldSpaceTransformMatrix(e);
					const auto& collider = e.GetComponent<SphereColliderComponent>();
					glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), glm::vec3(collider.Radius * 2.0f));
					renderer->SubmitPhysicsStaticDebugMesh(sphereDebugMesh, transform * colliderTransform);
				}
			}

			{
				auto view = m_Registry.view<CapsuleColliderComponent>();
				Ref<StaticMesh> capsuleDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetCapsuleDebugMesh());
				for (auto entity : view)
				{
					Entity e = { entity, this };
					glm::mat4 transform = GetWorldSpaceTransformMatrix(e);
					const auto& collider = e.GetComponent<CapsuleColliderComponent>();
					glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), glm::vec3(collider.Radius * 2.0f, collider.HalfHeight * 2.0f, collider.Radius * 2.0f));
					renderer->SubmitPhysicsStaticDebugMesh(capsuleDebugMesh, transform * colliderTransform);
				}
			}

			{
				auto view = m_Registry.view<MeshColliderComponent>();
				for (auto entity : view)
				{
					Entity e = { entity, this };
					glm::mat4 transform = GetWorldSpaceTransformMatrix(e);
					const auto& collider = e.GetComponent<MeshColliderComponent>();

					Ref<MeshColliderAsset> colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(collider.ColliderAsset);
					if (!colliderAsset) continue;

					Ref<Mesh> simpleDebugMesh = PhysicsSystem::GetMeshCache().GetDebugMesh(colliderAsset);
					if (simpleDebugMesh && colliderAsset->CollisionComplexity != ECollisionComplexity::UseComplexAsSimple)
					{
						renderer->SubmitPhysicsDebugMesh(simpleDebugMesh, collider.SubmeshIndex, transform);
					}

					Ref<StaticMesh> complexDebugMesh = PhysicsSystem::GetMeshCache().GetDebugStaticMesh(colliderAsset);
					if (complexDebugMesh && colliderAsset->CollisionComplexity != ECollisionComplexity::UseSimpleAsComplex)
					{
						renderer->SubmitPhysicsStaticDebugMesh(complexDebugMesh, transform, false);
					}
				}
			}
		}
	}

	void Scene::OnEvent(Event& e)
	{
	}

	// TODO: Is this deprecated???
	void Scene::OnRuntimeStart()
	{
		AL_PROFILE_FUNC()

		m_IsPlaying = true;
		m_ShouldSimulate = true;

		MiniAudioEngine::SetSceneContext(this);

		Ref _this = this;
		Application::Get().DispatchEvent<ScenePreStartEvent, true>(_this);

		auto& physicsSceneComponent = m_Registry.emplace<PhysicsSceneComponent>(m_SceneEntity);
		physicsSceneComponent.PhysicsWorld = PhysicsSystem::CreatePhysicsScene(_this);
		
		{	//--- Make sure we have an audio listener ---
			//===========================================

			// If no audio listeners were added by the user, create one on the main camera

			// TODO: make a user option to automatically set active listener to the main camera vs override

			// Main Camera should have listener component in case of fallback
			Entity mainCam; // TODO: Get listener as Editor Camera
			Entity listener;

			auto view = m_Registry.view<AudioListenerComponent>();
			bool listenerFound = !view.empty();

			if (mainCam.m_EntityHandle != entt::null)
			{
				if (!mainCam.HasComponent<AudioListenerComponent>())
				{
					mainCam.AddComponent<AudioListenerComponent>();
				}
			}

			if (listenerFound)
			{
				for (auto entity : view)
				{
					listener = { entity, this };
					if (listener.GetComponent<AudioListenerComponent>().Active)
					{
						listenerFound = true;
						break;
					}
					listenerFound = false;
				}
			}

			// If found listener has not been set Active, fallback to using Main Camera
			if (!listenerFound)
			{
				listener = mainCam;
			}

			// Don't update position if we faild to get active listener and Main Camera
			if (listener.m_EntityHandle != entt::null)
			{
				// Initialize listener's position
				auto transform = GetAudioTransform(GetWorldSpaceTransform(listener));
				MiniAudioEngine::Get().UpdateListenerPosition(transform);

				auto& listenerComponent = listener.GetComponent<AudioListenerComponent>();
				MiniAudioEngine::Get().UpdateListenerConeAttenuation(listenerComponent.ConeInnerAngleInRadians,
					listenerComponent.ConeOuterAngleInRadians,
					listenerComponent.ConeOuterGain);
			}
		}

		{	//--- Initialize audio component sound positions ---
			//==================================================

			auto view = m_Registry.view<AudioComponent>();

			std::vector<SoundSourceUpdateData> updateData;
			updateData.reserve(view.size());

			for (auto entity : view)
			{
				auto audioComponent = view.get(entity);

				Entity e = { entity, this };
				auto transform = GetAudioTransform(GetWorldSpaceTransform(e));

				glm::vec3 velocity{ 0.0f, 0.0f, 0.0f };
				updateData.emplace_back(SoundSourceUpdateData{ e.GetUUID(),
				transform,
				velocity,
				audioComponent.VolumeMultiplier,
				audioComponent.PitchMultiplier });
			}

			//--- Submit values to AudioEngine to update associated sound sources ---
			//-----------------------------------------------------------------------
			MiniAudioEngine::Get().SubmitSourceUpdateData(std::move(updateData));
		}

		m_IsPlaying = true;
		m_ShouldSimulate = true;

		physicsSceneComponent.PhysicsWorld->OnScenePostStart();

		Application::Get().DispatchEvent<ScenePostStartEvent, true>(_this);

		// Now that the scene has initialized, we can start sounds marked to "play on awake"
		// or the sounds that were deserialized in playing state (in the future).
		MiniAudioEngine::OnRuntimePlaying(m_SceneID);
	}

	void Scene::OnRuntimeStop()
	{
		Ref _this = this;
		Application::Get().DispatchEvent<ScenePreStopEvent, true>(_this);
		
		// TODO: Destroy the entire scene

		m_Registry.get<PhysicsSceneComponent>(m_SceneEntity).PhysicsWorld = nullptr;
		m_Registry.remove<PhysicsSceneComponent>(m_SceneEntity);

		MiniAudioEngine::SetSceneContext(nullptr);
		m_IsPlaying = false;
		m_ShouldSimulate = false;

		Application::Get().DispatchEvent<ScenePostStopEvent, true>(_this);
	}

	void Scene::OnSimulationStart()
	{
		Ref _this = this;
		Application::Get().DispatchEvent<ScenePreStartEvent, true>(_this);

		auto& physicsSceneComponent = m_Registry.emplace<PhysicsSceneComponent>(m_SceneEntity);
		physicsSceneComponent.PhysicsWorld = PhysicsSystem::CreatePhysicsScene(_this);

		m_ShouldSimulate = true;

		physicsSceneComponent.PhysicsWorld->OnScenePostStart();

		Application::Get().DispatchEvent<ScenePostStartEvent, true>(_this);
	}

	void Scene::OnSimulationStop()
	{
		Ref _this = this;
		Application::Get().DispatchEvent<ScenePreStopEvent, true>(_this);
		
		m_Registry.get<PhysicsSceneComponent>(m_SceneEntity).PhysicsWorld = nullptr;
		m_Registry.remove<PhysicsSceneComponent>(m_SceneEntity);

		m_ShouldSimulate = false;

		Application::Get().DispatchEvent<ScenePostStopEvent, true>(_this);
	}

	void Scene::OnAudioComponentConstruct(entt::registry& registry, entt::entity entity)
	{
		const auto entityID = registry.get<IDComponent>(entity).ID;
		AL_CORE_ASSERT(m_EntityIDMap.contains(entityID));
		registry.get<AudioComponent>(entity).ParentHandle = entityID;
		MiniAudioEngine::Get().OnAudibleEntityCreated(m_EntityIDMap.at(entityID));
	}

	void Scene::OnAudioComponentDestroy(entt::registry& registry, entt::entity entity)
	{
#if 0
		if (registry.has<IDComponent>(entity))
		{
			auto entityID = registry.get<IDComponent>(entity).ID;
			MiniAudioEngine::Get().OnAudioComponentDestroy(GetUUID(), entityID);
		}
#endif
	}

	void Scene::OnMeshColliderComponentConstruct(entt::registry& registry, entt::entity entity)
	{
		AL_PROFILE_FUNC()

		Entity e = { entity, this };
		auto& component = e.GetComponent<MeshColliderComponent>();
		if (AssetManager::IsAssetHandleValid(component.ColliderAsset))
		{
			PhysicsSystem::GetOrCreateColliderAsset(e, component);
		}
	}

	void Scene::OnMeshColliderComponentDestroy(entt::registry& registry, entt::entity entity)
	{
	}

	std::vector<glm::mat4> Scene::GetModelSpaceBoneTransforms(const std::vector<UUID>& boneEntityIds, Ref<Mesh> mesh)
	{
		std::vector<glm::mat4> boneTransforms(boneEntityIds.size());

		if (mesh->HasSkeleton())
		{
			const auto& skeleton = mesh->GetMeshSource()->GetSkeleton();

			// Can get mismatches if user changes which mesh an entity refers to after the bone entities have been set up
			// TODO(0x): need a better way to handle the bone entities
			//AL_CORE_ASSERT(boneEntityIds.size() == skeleton.GetNumBones(), "Wrong number of boneEntityIds for mesh skeleton!");
			for (uint32_t i = 0; i < std::min(skeleton.GetNumBones(), static_cast<uint32_t>(boneEntityIds.size())); ++i)
			{
				auto boneEntity = TryGetEntityWithUUID(boneEntityIds[i]);
				glm::mat4 localTransform = boneEntity ? boneEntity.GetComponent<TransformComponent>().GetTransform() : glm::identity<glm::mat4>();
				const auto parentIndex = skeleton.GetParentBoneIndex(i);
				boneTransforms[i] = (parentIndex == Skeleton::NullIndex) ? localTransform : boneTransforms[parentIndex] * localTransform;
			}
		}
		return boneTransforms;
	}

	void Scene::UpdateAnimation(Timestep ts, bool isRuntime)
	{
		const auto view = GetAllEntitiesWith<AnimationComponent>();
		for (const auto entity : view)
		{
			Entity e = { entity, this };

			auto& anim = e.GetComponent<AnimationComponent>();
			if (AssetManager::IsAssetHandleValid(anim.AnimationController))
			{
				// Note: GetAsset<> is quite heavy.  Some performance could be gained by avoiding doing it (e.g. cache the returned pointer)
				auto animationController = AssetManager::GetAsset<AnimationController>(anim.AnimationController);

				// If animation component has no bone entities that match the animation controller... then there is no point doing anything
				// because the animation controller does not animate any part of this entity.
				if (animationController && animationController->IsValid() && (!anim.BoneEntityIds.empty()))
				{
					auto& data = *anim.AnimationData;
					animationController->OnUpdate(ts, anim.EnableRootMotion, data);

					// Note: assumption here is that anim.BoneEntityIds[i] <=> animationController.Transform[i]
					// So there is no need to look up the mapping of mesh -> joint index
					AL_CORE_ASSERT(anim.BoneEntityIds.size() == data.m_LocalTranslations.size())
					AL_CORE_ASSERT(anim.BoneEntityIds.size() == data.m_LocalRotations.size())
					AL_CORE_ASSERT(anim.BoneEntityIds.size() == data.m_LocalScales.size())
					for (size_t i = 0; i < anim.BoneEntityIds.size(); ++i)
					{
						if (auto boneTransformEntity = TryGetEntityWithUUID(anim.BoneEntityIds[i]))
						{
							// Note: we're assuming there is always a transform component
							auto& transform = boneTransformEntity.GetComponent<TransformComponent>();
							transform.Translation = data.m_LocalTranslations[i];
							transform.SetRotation(data.m_LocalRotations[i]);
							transform.Scale = data.m_LocalScales[i];
						}
					}

					if (/*isRuntime &&*/ anim.EnableRootMotion)
					{
						if (auto rootMotionEntity = TryGetEntityWithUUID(anim.RootMotionTarget))
						{
							const auto parentEntity = rootMotionEntity.GetParent();
							glm::mat3 modelToWorld = GetWorldSpaceTransformMatrix(e); // glm::mat3 because don't need translation here
							glm::mat3 worldToTarget = parentEntity ? glm::inverse(glm::mat3{ GetWorldSpaceTransformMatrix(parentEntity) }) : glm::mat3(1.0f);

							// Figure out how to apply the root motion, depending on what components the target entity has
							auto& transform = rootMotionEntity.Transform();
							if (m_ShouldSimulate && rootMotionEntity.HasComponent<CharacterControllerComponent>())
							{
								// 1. target entity is a physics character controller
								//    => apply root motion to character pose
								Ref<CharacterController> controller = GetPhysicsScene()->GetCharacterController(rootMotionEntity);
								AL_CORE_ASSERT(controller)
								{
									// note: translation is applied to the physics controller
									//       rotation (which cannot be applied to the physics controller) is applied directly to the target entity's transform
									glm::vec3 displacement = worldToTarget * modelToWorld * data.m_RootMotion.Translation;
									controller->Move(displacement);
									transform.SetRotation(transform.GetRotation() * data.m_RootMotion.Rotation);
								}
							}
							else if (m_ShouldSimulate && rootMotionEntity.HasComponent<RigidBodyComponent>())
							{
								// 2. target entity is a physics rigid body.
								//    => apply root motion as kinematic target  (or do nothing if it isnt a kinematic rigidbody. We do not support attempting to convert root motion into physics impulses)
								//
								// QUESTION: Should we even support this?
								// Are there situations where you want to move a kinematic rigidbody via animation root motion? (vs. doing it with character controller, or without any physics at all)
								Ref<PhysicsBody> actor = GetPhysicsScene()->GetEntityBody(rootMotionEntity);
								AL_CORE_ASSERT(actor)
								if (actor->IsKinematic())
								{
									glm::vec3 position = transform.Translation + worldToTarget * modelToWorld * data.m_RootMotion.Translation;
									glm::quat rotation = transform.GetRotation() * data.m_RootMotion.Rotation;
									actor->SetKinematicTarget(position, rotation);
								}
							}
							else
							{
								// 3. either we aren't simulating physics, or the target entity is not a physics body
								//    => apply root motion directly to the target entity's transform
								transform.Translation += worldToTarget * modelToWorld * data.m_RootMotion.Translation;
								transform.SetRotation(transform.GetRotation() * data.m_RootMotion.Rotation);
							}
						}
					}
				}
			}
		}
	}
	
	void Scene::SetViewportSize(uint32_t width, uint32_t height)
	{
		m_ViewportWidth = width;
		m_ViewportHeight = height;
	}

	std::vector<UUID> Scene::GetAllChildren(Entity entity) const
	{
		std::vector<UUID> result;

		for (auto childID : entity.Children())
		{
			result.push_back(childID);

			std::vector<UUID> childChildrenIDs = GetAllChildren(GetEntityWithUUID(childID));
			result.reserve(result.size() + childChildrenIDs.size());
			result.insert(result.end(), childChildrenIDs.begin(), childChildrenIDs.end());
		}

		return result;
	}

	Entity Scene::CreateEntity(const std::string& name)
	{
		return CreateChildEntity({}, name);
	}

	Entity Scene::CreateChildEntity(Entity parent, const std::string& name)
	{
		AL_PROFILE_FUNC();

		auto entity = Entity{ m_Registry.create(), this };
		auto& idComponent = entity.AddComponent<IDComponent>();
		idComponent.ID = {};

		entity.AddComponent<TransformComponent>();
		if (!name.empty())
		{
			entity.AddComponent<TagComponent>(name);
		}

		entity.AddComponent<RelationshipComponent>();

		if (parent)
		{
			entity.SetParent(parent);
		}

		m_EntityIDMap[idComponent.ID] = entity;

		SortEntities();

		return entity;
	}

	Entity Scene::CreateEntityWithID(UUID uuid, const std::string& name, bool shouldSort)
	{
		AL_PROFILE_FUNC();

		auto entity = Entity{ m_Registry.create(), this };
		auto& idComponent = entity.AddComponent<IDComponent>();
		idComponent.ID = uuid;

		entity.AddComponent<TransformComponent>();
		if (!name.empty())
		{
			entity.AddComponent<TagComponent>(name);
		}

		entity.AddComponent<RelationshipComponent>();

		AL_CORE_ASSERT(!m_EntityIDMap.contains(uuid));
		m_EntityIDMap[uuid] = entity;

		if (shouldSort)
		{
			SortEntities();
		}

		return entity;
	}

	void Scene::SubmitToDestroyEntity(Entity entity)
	{
		bool isValid = m_Registry.valid((entt::entity)entity);
		if (!isValid)
		{
			AL_CORE_WARN_TAG("Scene", "Trying to destroy invalid entity! entt={0}", (uint32_t)entity);
			return;
		}

		SubmitPostUpdateFunc([entity]() { entity.m_Scene->DestroyEntity(entity); });
	}

	void Scene::DestroyEntity(Entity entity, bool excludeChildren, bool first)
	{
		AL_PROFILE_FUNC();

		if (!entity) return;

		if (entity.HasComponent<AudioComponent>())
		{
			MiniAudioEngine::Get().OnAudibleEntityDestroy(entity);
		}

		if (m_OnEntityDestroyedCallback)
		{
			m_OnEntityDestroyedCallback(entity);
		}

		if (!excludeChildren)
		{
			// NOTE(Yan): don't make this a foreach loop because entt will move the children
			//            vector in memory as entities/components get deleted
			for (size_t i = 0; i < entity.Children().size(); i++)
			{
				const auto childId = entity.Children()[i];
				const Entity child = GetEntityWithUUID(childId);
				DestroyEntity(child, excludeChildren, false);
			}
		}

		if (first)
		{
			if (auto parent = entity.GetParent(); parent)
			{
				parent.RemoveChild(entity);
			}
		}

		const UUID id = entity.GetUUID();

		if (SelectionManager::IsSelected(id))
		{
			SelectionManager::Deselect(id);
		}

		m_Registry.destroy(entity.m_EntityHandle);
		m_EntityIDMap.erase(id);

		SortEntities();
	}

	void Scene::DestroyEntity(UUID entityID, bool excludeChildren, bool first)
	{
		auto it = m_EntityIDMap.find(entityID);
		if (it == m_EntityIDMap.end()) return;
		DestroyEntity(it->second, excludeChildren, first);
	}

	void Scene::ResetTransformsToMesh(Entity entity, bool resetChildren)
	{
		if (entity.HasComponent<MeshComponent>())
		{
			const auto& mc = entity.GetComponent<MeshComponent>();
			if (AssetManager::IsAssetHandleValid(mc.Mesh))
			{
				Ref<Mesh> mesh = AssetManager::GetAsset<Mesh>(mc.Mesh);
				const auto& submeshes = mesh->GetMeshSource()->GetSubmeshes();
				if (submeshes.size() > mc.SubmeshIndex)
				{
					entity.Transform().SetTransform(submeshes[mc.SubmeshIndex].LocalTransform);
				}
			}
		}

		if (resetChildren)
		{
			for (const UUID childID : entity.Children())
			{
				const Entity child = GetEntityWithUUID(childID);
				ResetTransformsToMesh(child, resetChildren);
			}

		}
	}

	template<typename T>
	static void CopyComponent(entt::registry& dstRegistry, entt::registry& srcRegistry, const std::unordered_map<UUID, entt::entity>& enttMap)
	{
		auto srcEntities = srcRegistry.view<T>();
		for (auto srcEntity : srcEntities)
		{
			entt::entity destEntity = enttMap.at(srcRegistry.get<IDComponent>(srcEntity).ID);

			auto& srcComponent = srcRegistry.get<T>(srcEntity);
			auto& destComponent = dstRegistry.emplace_or_replace<T>(destEntity, srcComponent);
		}
	}

	Entity Scene::DuplicateEntity(Entity entity)
	{
		AL_PROFILE_FUNC();

		auto parentNewEntity = [&entity, scene = this](Entity newEntity)
		{
			if (auto parent = entity.GetParent(); parent)
			{
				newEntity.SetParentUUID(parent.GetUUID());
				parent.Children().push_back(newEntity.GetUUID());
			}
		};

		Entity newEntity;
		if (entity.HasComponent<TagComponent>())
		{
			newEntity = CreateEntity(entity.GetComponent<TagComponent>().Tag);
		}
		else
		{
			newEntity = CreateEntity();
		}

		CopyComponentIfExists<TransformComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		// NOTE(Peter): We can't use this method for copying the RelationshipComponent since we
		//				need to duplicate the entire child hierarchy and basically reconstruct the entire RelationshipComponent from the ground up
		//CopyComponentIfExists<RelationshipComponent>(newEntity.m_EntityHandle, entity.m_EntityHandle, m_Registry);
		CopyComponentIfExists<MeshComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<StaticMeshComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<AnimationComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<SpriteRendererComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<TextComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<RigidBodyComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<CharacterControllerComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<FixedJointComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<CompoundColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<BoxColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<SphereColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<CapsuleColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<MeshColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<DirectionalLightComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<PointLightComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<SpotLightComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<SkyLightComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<AudioComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<AudioListenerComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);

#if _DEBUG && 0
		// Check that nothing has been forgotten...
		bool foundAll = true;
		m_Registry.visit(entity, [&](entt::id_type type)
		{
			if (type != entt::type_index<RelationshipComponent>().value())
				bool foundOne = false;
			m_Registry.visit(newEntity, [type, &foundOne](entt::id_type newType) {if (newType == type) foundOne = true; });
			foundAll = foundAll && foundOne;
		});
		AL_CORE_ASSERT(foundAll, "At least one component was not duplicated - have you added a new component type and not dealt with it here?");
#endif

		const auto childIds = entity.Children(); // need to take a copy of children here, because the collection is mutated below
		for (const auto childId : childIds)
		{
			Entity childDuplicate = DuplicateEntity(GetEntityWithUUID(childId));

			// At this point childDuplicate is a child of entity, we need to remove it from that entity
			UnparentEntity(childDuplicate, false);

			childDuplicate.SetParentUUID(newEntity.GetUUID());
			newEntity.Children().push_back(childDuplicate.GetUUID());
		}

		parentNewEntity(newEntity);

		BuildBoneEntityIds(newEntity);

		return newEntity;
	}

	void Scene::BuildMeshEntityHierarchy(Entity parent, Ref<Mesh> mesh, const MeshNode& node, bool generateColliders)
	{
		Ref<MeshSource> meshSource = mesh->GetMeshSource();
		const auto& nodes = meshSource->GetNodes();

		// Skip empty root node
		if (node.IsRoot() && node.Submeshes.size() == 0)
		{
			for (const uint32_t child : node.Children)
			{
				BuildMeshEntityHierarchy(parent, mesh, nodes[child], generateColliders);
			}

			return;
		}

		Entity nodeEntity = CreateChildEntity(parent, node.Name);
		nodeEntity.Transform().SetTransform(node.LocalTransform);

		if (node.Submeshes.size() == 1)
		{
			// Node == Mesh in this case
			uint32_t submeshIndex = node.Submeshes[0];
			auto& mc = nodeEntity.AddComponent<MeshComponent>(mesh->Handle, submeshIndex);

			if (generateColliders)
			{
				auto& colliderComponent = nodeEntity.AddComponent<MeshColliderComponent>();
				Ref<MeshColliderAsset> colliderAsset = PhysicsSystem::GetOrCreateColliderAsset(nodeEntity, colliderComponent);
				colliderComponent.ColliderAsset = colliderAsset->Handle;
				colliderComponent.SubmeshIndex = submeshIndex;
				colliderComponent.UseSharedShape = colliderAsset->AlwaysShareShape;
				nodeEntity.AddComponent<RigidBodyComponent>();
			}
		}
		else if (node.Submeshes.size() > 1)
		{
			// Create one entity per child mesh, parented under node
			for (uint32_t i = 0; i < node.Submeshes.size(); i++)
			{
				uint32_t submeshIndex = node.Submeshes[i];

				// NOTE(Yan): original implemenation use to use "mesh name" from assimp;
				//            we don't store that so use node name instead. Maybe we
				//            should store it?
				Entity childEntity = CreateChildEntity(nodeEntity, node.Name);

				childEntity.AddComponent<MeshComponent>(mesh->Handle, submeshIndex);

				if (generateColliders)
				{
					auto& colliderComponent = childEntity.AddComponent<MeshColliderComponent>();
					Ref<MeshColliderAsset> colliderAsset = PhysicsSystem::GetOrCreateColliderAsset(childEntity, colliderComponent);
					colliderComponent.ColliderAsset = colliderAsset->Handle;
					colliderComponent.SubmeshIndex = submeshIndex;
					colliderComponent.UseSharedShape = colliderAsset->AlwaysShareShape;
					childEntity.AddComponent<RigidBodyComponent>();
				}
			}

		}

		for (const uint32_t child : node.Children)
		{
			BuildMeshEntityHierarchy(nodeEntity, mesh, nodes[child], generateColliders);
		}
	}

	Entity Scene::InstantiateMesh(Ref<Mesh> mesh, bool generateColliders)
	{
		auto& assetData = Library::GetEditorAssetManager()->GetMetadata(mesh->Handle);
		Entity rootEntity = CreateEntity(assetData.FilePath.stem().string());
		BuildMeshEntityHierarchy(rootEntity, mesh, mesh->GetMeshSource()->GetRootNode(), generateColliders);
		BuildBoneEntityIds(rootEntity);
		return rootEntity;
	}

	void Scene::BuildBoneEntityIds(const Entity& entity)
	{
		BuildMeshBoneEntityIds(entity, entity);
		BuildAnimationBoneEntityIds(entity, entity);
	}

	void Scene::BuildMeshBoneEntityIds(Entity entity, Entity rootEntity)
	{
		if (entity.HasComponent<MeshComponent>())
		{
			auto& mc = entity.GetComponent<MeshComponent>();
			auto mesh = AssetManager::GetAsset<Mesh>(mc.Mesh);
			if (mesh && mesh->HasSkeleton())
			{
				mc.BoneEntityIds = FindBoneEntityIds(entity, rootEntity, mesh);
			}
		}
		for (const auto childId : entity.Children())
		{
			const Entity child = GetEntityWithUUID(childId);
			BuildMeshBoneEntityIds(child, rootEntity);
		}
	}

	void Scene::BuildAnimationBoneEntityIds(Entity entity, const Entity& rootEntity)
	{
		if (entity.HasComponent<AnimationComponent>())
		{
			auto& anim = entity.GetComponent<AnimationComponent>();
			auto animationController = AssetManager::GetAsset<AnimationController>(anim.AnimationController);
			if (animationController && animationController->IsValid())
			{
				anim.BoneEntityIds = FindBoneEntityIds(entity, rootEntity, animationController);
			}
		}
		for (const auto childId : entity.Children())
		{
			const Entity child = GetEntityWithUUID(childId);
			BuildAnimationBoneEntityIds(child, rootEntity);
		}
	}

	std::vector<UUID> Scene::FindBoneEntityIds(Entity entity, Entity rootEntity, Ref<Mesh> mesh)
	{
		std::vector<UUID> boneEntityIds;
		// given an entity, find descendant entities holding the transforms for the specified mesh's bones
		if (mesh && mesh->HasSkeleton())
		{
			const Entity rootParentEntity = rootEntity ? rootEntity.GetParent() : rootEntity;
			const auto boneNames = mesh->GetMeshSource()->GetSkeleton().GetBoneNames();
			boneEntityIds.reserve(boneNames.size());
			bool foundAtLeastOne = false;
			for (const auto& boneName : boneNames)
			{
				bool found = false;
				Entity e = entity;
				while (e && e != rootParentEntity)
				{
					if (Entity boneEntity = TryGetDescendantEntityWithTag(e, boneName))
					{
						boneEntityIds.emplace_back(boneEntity.GetUUID());
						found = true;
						break;
					}
					e = e.GetParent();
				}
				if (found)
				{
					foundAtLeastOne = true;
				}
				else
				{
					boneEntityIds.emplace_back(0);
				}
			}
			if (!foundAtLeastOne)
			{
				boneEntityIds.resize(0);
			}
		}
		return boneEntityIds;
	}

	std::vector<UUID> Scene::FindBoneEntityIds(Entity entity, Entity rootEntity, Ref<AnimationController> animationController)
	{
		std::vector<UUID> boneEntityIds;
		// given a parent entity, find descendant entities holding the transforms for the specified animation controller's skeleton
		if (animationController && animationController->IsValid())
		{
			auto skeletonAsset = animationController->GetSkeletonAsset();
			if (skeletonAsset && skeletonAsset->IsValid())
			{
				const Entity rootParentEntity = rootEntity.GetParent();
				const auto boneNames = skeletonAsset->GetSkeleton().GetBoneNames();
				boneEntityIds.reserve(boneNames.size());
				bool foundAtLeastOne = false;
				for (const auto& boneName : boneNames)
				{
					bool found = false;
					Entity e = entity;
					while (e && e != rootParentEntity)
					{
						if (Entity boneEntity = TryGetDescendantEntityWithTag(entity, boneName))
						{
							boneEntityIds.emplace_back(boneEntity.GetUUID());
							found = true;
							break;
						}
						e = e.GetParent();
					}
					if (found)
					{
						foundAtLeastOne = true;
					}
					else
					{
						boneEntityIds.emplace_back(0);
					}
				}
				if (!foundAtLeastOne)
				{
					boneEntityIds.resize(0);
				}
			}
		}
		return boneEntityIds;
	}

	Entity Scene::GetEntityWithUUID(UUID id) const
	{
		AL_PROFILE_FUNC();
		AL_CORE_VERIFY(m_EntityIDMap.contains(id), "Invalid entity ID or entity doesn't exist in scene!");
		return m_EntityIDMap.at(id);
	}

	Entity Scene::TryGetEntityWithUUID(UUID id) const
	{
		//AL_PROFILE_FUNC();
		if (const auto iter = m_EntityIDMap.find(id); iter != m_EntityIDMap.end()) return iter->second;
		return Entity{};
	}

	Entity Scene::TryGetEntityWithTag(const std::string& tag)
	{
		AL_PROFILE_FUNC();

		const auto entities = GetAllEntitiesWith<TagComponent>();
		for (const auto e : entities)
		{
			if (entities.get<TagComponent>(e).Tag == tag) return Entity(e, this);
		}

		return Entity{};
	}

	Entity Scene::TryGetDescendantEntityWithTag(Entity entity, const std::string& tag)
	{
		AL_PROFILE_FUNC();

		if (entity)
		{
			if (entity.GetComponent<TagComponent>().Tag == tag) return entity;

			for (const auto childId : entity.Children())
			{
				if (Entity descendant = TryGetDescendantEntityWithTag(GetEntityWithUUID(childId), tag)) return descendant;
			}
		}
		return {};
	}

	void Scene::SortEntities()
	{
		m_Registry.sort<IDComponent>([&](const auto lhs, const auto rhs)
		{
			auto lhsEntity = m_EntityIDMap.find(lhs.ID);
			auto rhsEntity = m_EntityIDMap.find(rhs.ID);
			return static_cast<uint32_t>(lhsEntity->second) < static_cast<uint32_t>(rhsEntity->second);
		});
	}

	void Scene::ConvertToLocalSpace(Entity entity)
	{
		AL_PROFILE_FUNC();

		const Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());

		if (!parent) return;

		auto& transform = entity.Transform();
		const glm::mat4 parentTransform = GetWorldSpaceTransformMatrix(parent);
		const glm::mat4 localTransform = glm::inverse(parentTransform) * transform.GetTransform();
		transform.SetTransform(localTransform);
	}

	void Scene::ConvertToWorldSpace(Entity entity)
	{
		AL_PROFILE_FUNC();

		const Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());

		if (!parent) return;

		const glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
		auto& entityTransform = entity.Transform();
		entityTransform.SetTransform(transform);
	}

	glm::mat4 Scene::GetWorldSpaceTransformMatrix(Entity entity)
	{
		//AL_PROFILE_FUNC();

		glm::mat4 transform(1.0f);

		if (const Entity parent = TryGetEntityWithUUID(entity.GetParentUUID()))
		{
			transform = GetWorldSpaceTransformMatrix(parent);
		}

		return transform * entity.Transform().GetTransform();
	}

	// TODO: Definitely cache this at some point
	TransformComponent Scene::GetWorldSpaceTransform(Entity entity)
	{
		AL_PROFILE_FUNC();

		const glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
		TransformComponent transformComponent;
		transformComponent.SetTransform(transform);
		return transformComponent;
	}

	void Scene::ParentEntity(Entity entity, Entity parent)
	{
		AL_PROFILE_FUNC();

		if (parent.IsDescendantOf(entity))
		{
			UnparentEntity(parent);

			if (const Entity newParent = TryGetEntityWithUUID(entity.GetParentUUID()))
			{
				UnparentEntity(entity);
				ParentEntity(parent, newParent);
			}
		}
		else
		{
			if (Entity previousParent = TryGetEntityWithUUID(entity.GetParentUUID()))
			{
				UnparentEntity(entity);
			}
		}

		entity.SetParentUUID(parent.GetUUID());
		parent.Children().push_back(entity.GetUUID());

		ConvertToLocalSpace(entity);
	}

	void Scene::UnparentEntity(Entity entity, bool convertToWorldSpace)
	{
		AL_PROFILE_FUNC();

		Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());
		if (!parent) return;

		auto& parentChildren = parent.Children();
		std::erase(parentChildren, entity.GetUUID());

		if (convertToWorldSpace)
		{
			ConvertToWorldSpace(entity);
		}

		entity.SetParentUUID(0);
	}

	// Copy to runtime
	void Scene::CopyTo(Ref<Scene>& target)
	{
		AL_PROFILE_FUNC();

		// TODO(Yan): hack to prevent Box2D bodies from being created on copy via entt signals
		target->m_IsEditorScene = true;
		target->m_Name = m_Name;

		// Environment
		target->m_Light = m_Light;
		target->m_LightMultiplier = m_LightMultiplier;

		target->m_Environment = m_Environment;
		target->m_SkyboxLod = m_SkyboxLod;

		std::unordered_map<UUID, entt::entity> enttMap;
		const auto idComponents = m_Registry.view<IDComponent>();
		for (const auto entity : idComponents)
		{
			auto uuid = m_Registry.get<IDComponent>(entity).ID;
			auto name = m_Registry.get<TagComponent>(entity).Tag;
			const Entity e = target->CreateEntityWithID(uuid, name);
			enttMap[uuid] = e.m_EntityHandle;
		}

		CopyComponent<TagComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<TransformComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<RelationshipComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<MeshComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<StaticMeshComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<AnimationComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<DirectionalLightComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<PointLightComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<SpotLightComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<SkyLightComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<SpriteRendererComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<TextComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<RigidBodyComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<CharacterControllerComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<FixedJointComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<CompoundColliderComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<BoxColliderComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<SphereColliderComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<CapsuleColliderComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<MeshColliderComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<AudioComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<AudioListenerComponent>(target->m_Registry, m_Registry, enttMap);
		
		// Sort IdComponent by by entity handle (which is essentially the order in which they were created)
		// This ensures a consistent ordering when iterating IdComponent (for example: when rendering scene hierarchy panel)
		target->SortEntities();

		target->m_ViewportWidth = m_ViewportWidth;
		target->m_ViewportHeight = m_ViewportHeight;

		target->m_IsEditorScene = false;
	}

	Ref<Scene> Scene::GetScene(UUID uuid)
	{
		if (s_ActiveScenes.contains(uuid)) return s_ActiveScenes.at(uuid);

		return {};
	}

	Ref<PhysicsScene> Scene::GetPhysicsScene() const
	{
		if (!m_Registry.has<PhysicsSceneComponent>(m_SceneEntity)) return nullptr;
		return m_Registry.get<PhysicsSceneComponent>(m_SceneEntity).PhysicsWorld;
	}

	void Scene::OnSceneTransition(AssetHandle scene)
	{
		if (m_OnSceneTransitionCallback)
		{
			m_OnSceneTransitionCallback(scene);
		}

		// Debug
		if (!m_OnSceneTransitionCallback)
		{
			AL_CORE_WARN("Cannot transition scene - no callback set!");
		}
	}

	Ref<Scene> Scene::CreateEmpty()
	{
		return Ref<Scene>::Create("Empty", false, false);
	}

	static void InsertMeshMaterials(Ref<MeshSource> meshSource, std::unordered_set<AssetHandle>& assetList)
	{
		// Mesh materials
		const auto& materials = meshSource->GetMaterials();
		for (auto material : materials)
		{
			Ref<Texture2D> albedoTexture = material->GetTexture2D("u_AlbedoTexture");
			if (albedoTexture && albedoTexture->Handle) // White texture has Handle == 0
			{
				assetList.insert(albedoTexture->Handle);
			}

			Ref<Texture2D> normalTexture = material->GetTexture2D("u_NormalTexture");
			if (normalTexture && albedoTexture->Handle)
			{
				assetList.insert(normalTexture->Handle);
			}

			Ref<Texture2D> metalnessTexture = material->GetTexture2D("u_MetalnessTexture");
			if (metalnessTexture && albedoTexture->Handle)
			{
				assetList.insert(metalnessTexture->Handle);
			}

			Ref<Texture2D> roughnessTexture = material->GetTexture2D("u_RoughnessTexture");
			if (roughnessTexture && albedoTexture->Handle)
			{
				assetList.insert(roughnessTexture->Handle);
			}
		}
	}

	std::unordered_set<AssetHandle> Scene::GetAssetList()
	{
		std::unordered_set<AssetHandle> assetList;
		std::unordered_set<AssetHandle> missingAssets; // TODO(Yan): debug only

		// MeshComponent
		{
			auto view = m_Registry.view<MeshComponent>();
			for (auto entity : view)
			{
				auto& mc = m_Registry.get<MeshComponent>(entity);
				if (mc.Mesh)
				{
					if (AssetManager::IsMemoryAsset(mc.Mesh)) continue;

					if (AssetManager::IsAssetHandleValid(mc.Mesh))
					{
						assetList.insert(mc.Mesh);

						// MeshSource is required too
						Ref<Mesh> mesh = AssetManager::GetAsset<Mesh>(mc.Mesh);
						if (!mesh) continue;

						Ref<MeshSource> meshSource = mesh->GetMeshSource();
						if (meshSource && AssetManager::IsAssetHandleValid(meshSource->Handle))
						{
							assetList.insert(meshSource->Handle);
							InsertMeshMaterials(meshSource, assetList);
						}
					}
					else
					{
						missingAssets.insert(mc.Mesh);
					}
				}

				if (mc.MaterialTable)
				{
					auto& materialAssets = mc.MaterialTable->GetMaterials();
					for (auto& materialAssetHandle : materialAssets | std::views::values)
					{
						if (AssetManager::IsAssetHandleValid(materialAssetHandle))
						{
							assetList.insert(materialAssetHandle);

							Ref<MaterialAsset> materialAsset = AssetManager::GetAsset<MaterialAsset>(materialAssetHandle);

							std::array textures = {
								materialAsset->GetAlbedoMap(),
								materialAsset->GetNormalMap(),
								materialAsset->GetMetalnessMap(),
								materialAsset->GetRoughnessMap()
							};

							// Textures
							for (auto texture : textures)
							{
								if (texture)
								{
									assetList.insert(texture->Handle);
								}
							}
						}
						else
						{
							missingAssets.insert(materialAssetHandle);
						}
					}
				}
			}
		}
		// StaticMeshComponent
		{
			auto view = m_Registry.view<StaticMeshComponent>();
			for (auto entity : view)
			{
				auto& mc = m_Registry.get<StaticMeshComponent>(entity);
				if (mc.StaticMesh)
				{
					if (AssetManager::IsMemoryAsset(mc.StaticMesh)) continue;

					if (AssetManager::IsAssetHandleValid(mc.StaticMesh))
					{
						assetList.insert(mc.StaticMesh);

						// MeshSource is required too
						Ref<StaticMesh> mesh = AssetManager::GetAsset<StaticMesh>(mc.StaticMesh);
						Ref<MeshSource> meshSource = mesh->GetMeshSource();
						if (meshSource && AssetManager::IsAssetHandleValid(meshSource->Handle))
						{
							assetList.insert(meshSource->Handle);
							InsertMeshMaterials(meshSource, assetList);
						}
					}
					else
					{
						missingAssets.insert(mc.StaticMesh);
					}
				}

				if (mc.MaterialTable)
				{
					auto& materialAssets = mc.MaterialTable->GetMaterials();
					for (auto& materialAssetHandle : materialAssets | std::views::values)
					{
						if (AssetManager::IsAssetHandleValid(materialAssetHandle))
						{
							assetList.insert(materialAssetHandle);

							Ref<MaterialAsset> materialAsset = AssetManager::GetAsset<MaterialAsset>(materialAssetHandle);

							std::array textures = {
								materialAsset->GetAlbedoMap(),
								materialAsset->GetNormalMap(),
								materialAsset->GetMetalnessMap(),
								materialAsset->GetRoughnessMap()
							};

							// Textures
							for (auto texture : textures)
							{
								if (texture)
								{
									assetList.insert(texture->Handle);
								}
							}
						}
						else
						{
							missingAssets.insert(materialAssetHandle);
						}
					}
				}
			}
		}
		// AnimationComponent
		{
			auto view = m_Registry.view<AnimationComponent>();
			for (auto entity : view)
			{
				const auto& ac = m_Registry.get<AnimationComponent>(entity);
				if (ac.AnimationController)
				{
					if (AssetManager::IsMemoryAsset(ac.AnimationController))
						continue;

					if (AssetManager::IsAssetHandleValid(ac.AnimationController))
					{
						assetList.insert(ac.AnimationController);

						Ref<AnimationController> animationController = AssetManager::GetAsset<AnimationController>(ac.AnimationController);
						if (Ref<SkeletonAsset> skeletonAsset = animationController->GetSkeletonAsset())
						{
							assetList.insert(skeletonAsset->Handle);

							// MeshSource is required also
							Ref<MeshSource> meshSource = skeletonAsset->GetMeshSource();
							if (meshSource && AssetManager::IsAssetHandleValid(meshSource->Handle))
							{
								assetList.insert(meshSource->Handle);
								InsertMeshMaterials(meshSource, assetList);
							}
						}

						const auto& animationStates = animationController->GetAnimationStates();
						for (auto animationState : animationStates)
						{
							if (Ref<AnimationAsset> animationAsset = animationState->GetAnimationAsset())
							{
								assetList.insert(animationAsset->Handle);

								// MeshSource is required also
								Ref<MeshSource> meshSource = animationAsset->GetMeshSource();
								if (meshSource && AssetManager::IsAssetHandleValid(meshSource->Handle))
								{
									assetList.insert(meshSource->Handle);
									InsertMeshMaterials(meshSource, assetList);
								}
							}
						}
					}
					else
					{
						missingAssets.insert(ac.AnimationController);
					}
				}
			}
		}
		// SpriteRendererComponent
		{
			auto view = m_Registry.view<SpriteRendererComponent>();
			for (auto entity : view)
			{
				const auto& src = m_Registry.get<SpriteRendererComponent>(entity);
				if (src.Texture)
				{
					if (AssetManager::IsMemoryAsset(src.Texture)) continue;

					if (AssetManager::IsAssetHandleValid(src.Texture))
					{
						assetList.insert(src.Texture);
					}
					else
					{
						missingAssets.insert(src.Texture);
					}
				}
			}
		}
		// TextComponent
		{
			auto view = m_Registry.view<TextComponent>();
			for (auto entity : view)
			{
				const auto& tc = m_Registry.get<TextComponent>(entity);
				if (tc.FontHandle)
				{
					if (AssetManager::IsMemoryAsset(tc.FontHandle)) continue;

					if (AssetManager::IsAssetHandleValid(tc.FontHandle))
					{
						assetList.insert(tc.FontHandle);
					}
					else
					{
						missingAssets.insert(tc.FontHandle);
					}
				}
			}
		}
		// BoxColliderComponent
		{
			auto view = m_Registry.view<BoxColliderComponent>();
			for (auto entity : view)
			{
				const auto& bcc = m_Registry.get<BoxColliderComponent>(entity);
			}
		}
		// SphereColliderComponent
		{
			auto view = m_Registry.view<SphereColliderComponent>();
			for (auto entity : view)
			{
				const auto& scc = m_Registry.get<SphereColliderComponent>(entity);
			}
		}
		// CapsuleColliderComponent
		{
			auto view = m_Registry.view<CapsuleColliderComponent>();
			for (auto entity : view)
			{
				const auto& ccc = m_Registry.get<CapsuleColliderComponent>(entity);
			}
		}
		// MeshColliderComponent
		{
			auto view = m_Registry.view<MeshColliderComponent>();
			for (auto entity : view)
			{
				const auto& mcc = m_Registry.get<MeshColliderComponent>(entity);
				if (mcc.ColliderAsset)
				{
					if (AssetManager::IsMemoryAsset(mcc.ColliderAsset)) continue;

					if (AssetManager::IsAssetHandleValid(mcc.ColliderAsset))
					{
						assetList.insert(mcc.ColliderAsset);
					}
					else
					{
						missingAssets.insert(mcc.ColliderAsset);
					}
				}
			}
		}
		// SkyLightComponent
		{
			auto view = m_Registry.view<SkyLightComponent>();
			for (auto entity : view)
			{
				const auto& slc = m_Registry.get<SkyLightComponent>(entity);
				if (slc.SceneEnvironment)
				{
					if (AssetManager::IsMemoryAsset(slc.SceneEnvironment))
						continue;

					if (AssetManager::IsAssetHandleValid(slc.SceneEnvironment))
					{
						assetList.insert(slc.SceneEnvironment);
					}
					else
					{
						missingAssets.insert(slc.SceneEnvironment);
					}
				}
			}
		}

		//AL_CORE_WARN("{} assets ({} missing)", assetList.size(), missingAssets.size());
		return assetList;
	}
}
