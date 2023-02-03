#include "alpch.h"
#include "Scene.h"

#include "Entity.h"

#include "Components.h"

#include "Almond/Renderer/SceneRenderer.h"
#include "Almond/Editor/EditorCamera.h"

#include "Almond/Asset/AssetManager.h"

#include "Almond/Renderer/Renderer2D.h"
#include "Almond/Physics/3D/PhysicsSystem.h"
#include "Almond/Physics/3D/PhysicsScene.h"
#include "Almond/Audio/AudioEngine.h"
#include "Almond/Audio/AudioComponent.h"

#include "Almond/Math/Math.h"
#include "Almond/Renderer/Renderer.h"

#include "Almond/Editor/SelectionManager.h"

#include "Almond/Debug/Profiler.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <assimp/scene.h>


namespace Almond
{
	std::unordered_map<UUID, Scene*> s_ActiveScenes;

	struct SceneComponent
	{
		UUID SceneID;
	};

	namespace Utils {
		glm::mat4 Mat4FromAssimpMat4(const aiMatrix4x4& matrix);
	}

	struct PhysicsSceneComponent
	{
		Ref<PhysicsScene> World;
	};

	// If this function becomes needed outside of Scene.cpp, then consider moving it to be a a constructor for AudioTransform.
	// That would couple Audio.h to Comopnents.h though, which is why I haven't done it that way.
	Audio::Transform GetAudioTransform(const TransformComponent& transformComponent) {
		const auto rotationQuat = glm::quat(transformComponent.Rotation);
<<<<<<< HEAD
		return {transformComponent.Translation,
=======
		return {
			transformComponent.Translation,
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			rotationQuat * glm::vec3(0.0f, 0.0f, -1.0f) /* orientation */,
			rotationQuat * glm::vec3(0.0f, 1.0f, 0.0f)  /* up */
		};
	}

<<<<<<< HEAD
	Scene::Scene(std::string name, bool isEditorScene, const bool initialize)
		: m_Name(std::move(name)), m_IsEditorScene(isEditorScene)
=======
	Scene::Scene(const std::string& name, bool isEditorScene, const bool initialize)
		: m_Name(name), m_IsEditorScene(isEditorScene)
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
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

		m_Registry.emplace<PhysicsSceneComponent>(m_SceneEntity, Ref<PhysicsScene>::Create());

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

<<<<<<< HEAD
	// Merge OnUpdate/Render into one function?
	void Scene::OnUpdate(Timestep ts)
	{
		AL_PROFILE_FUNC();

		auto physicsScene = GetPhysicsScene();

		if (m_ShouldSimulate)
		{
			physicsScene->Simulate(ts);

=======
	Entity Scene::GetEditorCameraEntity()
	{
		AL_PROFILE_FUNC();

		// TODO: add settings for play sounds in the second viewport
		const auto view = m_Registry.view<CameraComponent>();
		for (auto entity : view)
		{
			if (m_Registry.get<CameraComponent>(entity).Type == CameraComponent::CameraType::EditorCamera) return { entity, this };
		}
		return {};
	}

	// Merge OnUpdate/Render into one function?
	void Scene::OnUpdate(Timestep ts)
	{
		AL_PROFILE_FUNC();

		auto physicsScene = GetPhysicsScene();

		if (m_ShouldSimulate)
		{
			physicsScene->Simulate(ts);

>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			if (m_IsPlaying)
			{
				AL_PROFILE_FUNC("Scene::OnUpdate - C# OnUpdate");
				
					for (auto&& fn : m_PostUpdateQueue)
					{
						fn();
					}
				m_PostUpdateQueue.clear();
			}
		}

		{	//--- Update Audio Listener ---
			//=============================


			// TODO: should probably store active listener handle somewhere
			//		and subscribe to destroy and created events to update the handle?

			AL_PROFILE_FUNC("Scene::OnUpdate - Update Audio Listener");
			auto view = m_Registry.view<AudioListenerComponent>();
			Entity listener;
			for (auto entity : view)
			{
				Entity e = { entity, this };
				if (auto& listenerComponent = e.GetComponent<AudioListenerComponent>(); listenerComponent.Active)
				{
					listener = e;
					auto transform = GetAudioTransform(GetWorldSpaceTransform(listener));
					MiniAudioEngine::Get().UpdateListenerPosition(transform);
					MiniAudioEngine::Get().UpdateListenerConeAttenuation(listenerComponent.ConeInnerAngleInRadians,
																		 listenerComponent.ConeOuterAngleInRadians,
																		 listenerComponent.ConeOuterGain);

					if (auto physicsActor = physicsScene->GetActor(listener))
					{
						if (physicsActor->IsDynamic())
						{
							MiniAudioEngine::Get().UpdateListenerVelocity(physicsActor->GetLinearVelocity());
						}
					}
					break;
				}
			}

<<<<<<< HEAD
			// TODO: Add editor camera listener
			//// If listener wasn't found, fallback to using main camera as an active listener
			//if (listener.m_EntityHandle == entt::null)
			//{
			//	listener = GetEditorCameraEntity();
			//	if (listener.m_EntityHandle != entt::null)
			//	{
			//		// If camera was changed or destroyed during Runtime, it might not have Listener Component (?)
			//		if (!listener.HasComponent<AudioListenerComponent>())
			//		{
			//			listener.AddComponent<AudioListenerComponent>();
			//		}

			//		auto transform = GetAudioTransform(GetWorldSpaceTransform(listener));
			//		MiniAudioEngine::Get().UpdateListenerPosition(transform);

			//		auto& listenerComponent = listener.GetComponent<AudioListenerComponent>();
			//		MiniAudioEngine::Get().UpdateListenerConeAttenuation(listenerComponent.ConeInnerAngleInRadians,
			//			listenerComponent.ConeOuterAngleInRadians,
			//			listenerComponent.ConeOuterGain);

			//		if (auto physicsActor = physicsScene->GetActor(listener))
			//		{
			//			if (physicsActor->IsDynamic())
			//			{
			//				MiniAudioEngine::Get().UpdateListenerVelocity(physicsActor->GetLinearVelocity());
			//			}
			//		}
			//	}
			//}

=======
			// If listener wasn't found, fallback to using main camera as an active listener
			if (listener.m_EntityHandle == entt::null)
			{
				
				listener = GetEditorCameraEntity();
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

					if (auto physicsActor = physicsScene->GetActor(listener))
					{
						if (physicsActor->IsDynamic())
						{
							MiniAudioEngine::Get().UpdateListenerVelocity(physicsActor->GetLinearVelocity());
						}
					}
				}
			}
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			//! If we don't have Main Camera in the scene, nor any user created Listeners,
			//! we won't be able to hear any sound!
			//! Unless there's a way to retrieve the editor's camera,
			//! which is not a part of this runtime scene.

			//? allow updating listener settings at runtime?
			//auto& audioListenerComponent = view.get(entity); 
		}

		{	//--- Update Audio Components ---
			//===============================

			AL_PROFILE_FUNC("Scene::OnUpdate - Update Audio Components");
			auto view = m_Registry.view<AudioComponent>();

			std::vector<Entity> deadEntities;
			deadEntities.reserve(view.size());

			std::vector<SoundSourceUpdateData> updateData;
			updateData.reserve(view.size());

			for (auto entity : view)
			{
				Entity e = { entity, this };
				auto& audioComponent = e.GetComponent<AudioComponent>();

				// 1. Handle Audio Components marked for Auto Destroy

				// AutoDestroy flag is only set for "one-shot" sounds
				if (audioComponent.bAutoDestroy && audioComponent.bMarkedForDestroy)
				{
					deadEntities.push_back(e);
					continue;
				}

				// 2. Update positions of associated sound sources
				auto transform = GetAudioTransform(GetWorldSpaceTransform(e));

				// 3. Update velocities of associated sound sources
				glm::vec3 velocity{ 0.0f, 0.0f, 0.0f };
				if (auto physicsActor = physicsScene->GetActor(e))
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
			MiniAudioEngine::Get().SubmitSourceUpdateData(updateData);

			for (int i = static_cast<int>(deadEntities.size()) - 1; i >= 0; i--)
			{
				DestroyEntity(deadEntities[i]);
			}
		}

	}

	// TODO: Is this deprecated???
<<<<<<< HEAD
	 void Scene::OnRenderRuntime(Ref<SceneRenderer> renderer, Timestep ts, EditorCamera& editorCamera)
	 {
	 	AL_PROFILE_FUNC();
	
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
	 			//Point Lights
	 			{
	 				auto pointLights = m_Registry.group<PointLightComponent>(entt::get<TransformComponent>);
	 				m_LightEnvironment.PointLights.resize(pointLights.size());
	 				uint32_t pointLightIndex = 0;
	 				for (auto e : pointLights)
	 				{
	 					Entity entity(e, this);
	 					auto [transformComponent, lightComponent] = pointLights.get<TransformComponent, PointLightComponent>(e);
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
	
	 		}
	 	}
	
	 	// TODO: only one sky light at the moment!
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
	 	}
	
	 	renderer->SetScene(this);
	 	renderer->BeginScene({ editorCamera, cameraViewMatrix, editorCamera.GetNearClip(), editorCamera.GetFarClip(), editorCamera.GetVerticalFOV() });
	
	 	// Render Static Meshes
	 	{
	 		auto group = m_Registry.group<StaticMeshComponent>(entt::get<TransformComponent>);
	 		for (auto entity : group)
	 		{
	 			AL_PROFILE_FUNC("Scene-SubmitStaticMesh");
	 			auto [transformComponent, staticMeshComponent] = group.get<TransformComponent, StaticMeshComponent>(entity);
	 			if (AssetManager::IsAssetHandleValid(staticMeshComponent.StaticMesh))
	 			{
	 				auto staticMesh = AssetManager::GetAsset<StaticMesh>(staticMeshComponent.StaticMesh);
	 				if (!staticMesh->IsFlagSet(AssetFlag::Missing))
	 				{
	 					Entity e = Entity(entity, this);
	 					glm::mat4 transform = GetWorldSpaceTransformMatrix(e, true);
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
	 			AL_PROFILE_FUNC("Scene-SubmitDynamicMesh");
	 			auto [transformComponent, meshComponent] = view.get<TransformComponent, MeshComponent>(entity);
	 			if (AssetManager::IsAssetHandleValid(meshComponent.Mesh))
	 			{
	 				auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh);
	 				if (!mesh->IsFlagSet(AssetFlag::Missing))
	 				{
	 					mesh->OnUpdate(ts);
	 					Entity e = Entity(entity, this);
	 					glm::mat4 transform = GetWorldSpaceTransformMatrix(e, true);
	 					renderer->SubmitMesh(mesh, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform);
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
	 			#if TODO_SPRITES
	 			auto group = m_Registry.group<TransformComponent>(entt::get<SpriteRenderer>);
	 			for (auto entity : group)
	 			{
	 				auto [transformComponent, spriteRendererComponent] = group.get<TransformComponent, SpriteRenderer>(entity);
	 				if (spriteRendererComponent.Texture)
	 					Renderer2D::DrawQuad(transformComponent.Transform, spriteRendererComponent.Texture, spriteRendererComponent.TilingFactor);
	 				else
	 					Renderer2D::DrawQuad(transformComponent.Transform, spriteRendererComponent.Color);
	 			}
	 			#endif
	 			auto group = m_Registry.group<TransformComponent>(entt::get<TextComponent>);
	 			for (auto entity : group)
	 			{
	 				auto [transformComponent, textComponent] = group.get<TransformComponent, TextComponent>(entity);
	 				Entity e = Entity(entity, this);
	 				auto font = Font::GetFontAssetForTextComponent(textComponent);
	 				renderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e), textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing, textComponent.Kerning);
	 			}
	 		}
	
	 		renderer2D->EndScene();
	 	}
	 }
=======
	// void Scene::OnRenderRuntime(Ref<SceneRenderer> renderer, Timestep ts)
	// {
	// 	AL_PROFILE_FUNC();
	//
	// 	/////////////////////////////////////////////////////////////////////
	// 	// RENDER 3D SCENE
	// 	/////////////////////////////////////////////////////////////////////
	// 	Entity cameraEntity = GetEditorCameraEntity();
	// 	if (!cameraEntity) return;
	//
	// 	glm::mat4 cameraViewMatrix = glm::inverse(GetWorldSpaceTransformMatrix(cameraEntity));
	// 	AL_CORE_ASSERT(cameraEntity, "Scene does not contain any cameras!");
	// 	SceneCamera& camera = cameraEntity.GetComponent<CameraComponent>();
	// 	camera.SetViewportSize(m_ViewportWidth, m_ViewportHeight);
	//
	// 	// Process lights
	// 	{
	// 		m_LightEnvironment = LightEnvironment();
	// 		// Directional Lights	
	// 		{
	// 			auto lights = m_Registry.group<DirectionalLightComponent>(entt::get<TransformComponent>);
	// 			uint32_t directionalLightIndex = 0;
	// 			for (auto entity : lights)
	// 			{
	// 				auto [transformComponent, lightComponent] = lights.get<TransformComponent, DirectionalLightComponent>(entity);
	// 				glm::vec3 direction = -glm::normalize(glm::mat3(transformComponent.GetTransform()) * glm::vec3(1.0f));
	// 				m_LightEnvironment.DirectionalLights[directionalLightIndex++] =
	// 				{
	// 					direction,
	// 					lightComponent.Radiance,
	// 					lightComponent.Intensity,
	// 					lightComponent.ShadowAmount,
	// 					lightComponent.CastShadows,
	// 				};
	// 			}
	// 			//Point Lights
	// 			{
	// 				auto pointLights = m_Registry.group<PointLightComponent>(entt::get<TransformComponent>);
	// 				m_LightEnvironment.PointLights.resize(pointLights.size());
	// 				uint32_t pointLightIndex = 0;
	// 				for (auto e : pointLights)
	// 				{
	// 					Entity entity(e, this);
	// 					auto [transformComponent, lightComponent] = pointLights.get<TransformComponent, PointLightComponent>(e);
	// 					auto transform = entity.HasComponent<RigidBodyComponent>() ? entity.Transform() : GetWorldSpaceTransform(entity);
	// 					m_LightEnvironment.PointLights[pointLightIndex++] = {
	// 						transform.Translation,
	// 						lightComponent.Intensity,
	// 						lightComponent.Radiance,
	// 						lightComponent.MinRadius,
	// 						lightComponent.Radius,
	// 						lightComponent.Falloff,
	// 						lightComponent.LightSize,
	// 						lightComponent.CastsShadows,
	// 					};
	// 				}
	// 			}
	//
	// 		}
	// 	}
	//
	// 	// TODO: only one sky light at the moment!
	// 	{
	// 		auto lights = m_Registry.group<SkyLightComponent>(entt::get<TransformComponent>);
	// 		if (lights.empty())
	// 		{
	// 			m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(), Renderer::GetBlackCubeTexture());
	// 		}
	//
	// 		for (auto entity : lights)
	// 		{
	// 			auto [transformComponent, skyLightComponent] = lights.get<TransformComponent, SkyLightComponent>(entity);
	// 			if (!AssetManager::IsAssetHandleValid(skyLightComponent.SceneEnvironment) && skyLightComponent.DynamicSky)
	// 			{
	// 				Ref<TextureCube> preethamEnv = Renderer::CreatePreethamSky(skyLightComponent.TurbidityAzimuthInclination.x, skyLightComponent.TurbidityAzimuthInclination.y, skyLightComponent.TurbidityAzimuthInclination.z);
	// 				skyLightComponent.SceneEnvironment = AssetManager::CreateMemoryOnlyAsset<Environment>(preethamEnv, preethamEnv);
	// 			}
	// 			m_Environment = AssetManager::GetAsset<Environment>(skyLightComponent.SceneEnvironment);
	// 			m_EnvironmentIntensity = skyLightComponent.Intensity;
	// 			m_SkyboxLod = skyLightComponent.Lod;
	// 		}
	// 	}
	//
	// 	renderer->SetScene(this);
	// 	renderer->BeginScene({ camera, cameraViewMatrix, camera.GetPerspectiveNearClip(), camera.GetPerspectiveFarClip(), camera.GetRadPerspectiveVerticalFOV() });
	//
	// 	// Render Static Meshes
	// 	{
	// 		auto group = m_Registry.group<StaticMeshComponent>(entt::get<TransformComponent>);
	// 		for (auto entity : group)
	// 		{
	// 			AL_PROFILE_FUNC("Scene-SubmitStaticMesh");
	// 			auto [transformComponent, staticMeshComponent] = group.get<TransformComponent, StaticMeshComponent>(entity);
	// 			if (AssetManager::IsAssetHandleValid(staticMeshComponent.StaticMesh))
	// 			{
	// 				auto staticMesh = AssetManager::GetAsset<StaticMesh>(staticMeshComponent.StaticMesh);
	// 				if (!staticMesh->IsFlagSet(AssetFlag::Missing))
	// 				{
	// 					Entity e = Entity(entity, this);
	// 					glm::mat4 transform = GetWorldSpaceTransformMatrix(e, true);
	// 					renderer->SubmitStaticMesh(staticMesh, staticMeshComponent.MaterialTable, transform);
	// 				}
	// 			}
	// 		}
	// 	}
	//
	// 	// Render Dynamic Meshes
	// 	{
	// 		auto view = m_Registry.view<MeshComponent, TransformComponent>();
	// 		for (auto entity : view)
	// 		{
	// 			AL_PROFILE_FUNC("Scene-SubmitDynamicMesh");
	// 			auto [transformComponent, meshComponent] = view.get<TransformComponent, MeshComponent>(entity);
	// 			if (AssetManager::IsAssetHandleValid(meshComponent.Mesh))
	// 			{
	// 				auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh);
	// 				if (!mesh->IsFlagSet(AssetFlag::Missing))
	// 				{
	// 					mesh->OnUpdate(ts);
	// 					Entity e = Entity(entity, this);
	// 					glm::mat4 transform = GetWorldSpaceTransformMatrix(e, true);
	// 					renderer->SubmitMesh(mesh, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform);
	// 				}
	// 			}
	// 		}
	// 	}
	//
	// 	RenderPhysicsDebug(renderer, true);
	//
	// 	renderer->EndScene();
	// 	/////////////////////////////////////////////////////////////////////
	// 	// Render 2D
	// 	if (renderer->GetFinalPassImage())
	// 	{
	// 		Ref<Renderer2D> renderer2D = renderer->GetRenderer2D();
	//
	// 		renderer2D->BeginScene(camera.GetProjectionMatrix() * cameraViewMatrix, cameraViewMatrix);
	// 		renderer2D->SetTargetRenderPass(renderer->GetExternalCompositeRenderPass());
	// 		{
	// 			#if TODO_SPRITES
	// 			auto group = m_Registry.group<TransformComponent>(entt::get<SpriteRenderer>);
	// 			for (auto entity : group)
	// 			{
	// 				auto [transformComponent, spriteRendererComponent] = group.get<TransformComponent, SpriteRenderer>(entity);
	// 				if (spriteRendererComponent.Texture)
	// 					Renderer2D::DrawQuad(transformComponent.Transform, spriteRendererComponent.Texture, spriteRendererComponent.TilingFactor);
	// 				else
	// 					Renderer2D::DrawQuad(transformComponent.Transform, spriteRendererComponent.Color);
	// 			}
	// 			#endif
	// 			auto group = m_Registry.group<TransformComponent>(entt::get<TextComponent>);
	// 			for (auto entity : group)
	// 			{
	// 				auto [transformComponent, textComponent] = group.get<TransformComponent, TextComponent>(entity);
	// 				Entity e = Entity(entity, this);
	// 				auto font = Font::GetFontAssetForTextComponent(textComponent);
	// 				renderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e), textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing, textComponent.Kerning);
	// 			}
	// 		}
	//
	// 		renderer2D->EndScene();
	// 	}
	// }
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

	void Scene::OnRenderEditor(Ref<SceneRenderer> renderer, Timestep ts, const EditorCamera& editorCamera)
	{
		AL_PROFILE_FUNC();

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
			//Point Lights
			{
				auto pointLights = m_Registry.group<PointLightComponent>(entt::get<TransformComponent>);
				m_LightEnvironment.PointLights.resize(pointLights.size());
				uint32_t pointLightIndex = 0;
				for (auto entity : pointLights)
				{
					auto [transformComponent, lightComponent] = pointLights.get<TransformComponent, PointLightComponent>(entity);
					auto transform = GetWorldSpaceTransform({ entity, this });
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
		}

		renderer->SetScene(this);
		renderer->BeginScene({ static_cast<Camera>(editorCamera), editorCamera.GetViewMatrix(), editorCamera.GetNearClip(), editorCamera.GetFarClip(), editorCamera.GetVerticalFOV() });

		// Render Static Meshes
		{
			auto group = m_Registry.group<StaticMeshComponent>(entt::get<TransformComponent>);
			for (auto entity : group)
			{
				auto [transformComponent, staticMeshComponent] = group.get<TransformComponent, StaticMeshComponent>(entity);
				auto staticMesh = AssetManager::GetAsset<StaticMesh>(staticMeshComponent.StaticMesh);
				if (staticMesh && !staticMesh->IsFlagSet(AssetFlag::Missing))
				{
					Entity e = { entity, this };
					glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

					if (SelectionManager::IsSelected(e.GetUUID()))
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
				auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh);
				if (mesh && !mesh->IsFlagSet(AssetFlag::Missing))
				{
					mesh->OnUpdate(ts);
					Entity e = { entity, this };
					glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

					// TODO: Should we render (logically)
					if (SelectionManager::IsSelected(e.GetUUID()))
					{
						renderer->SubmitSelectedMesh(mesh, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform);
					}
					else
					{
						renderer->SubmitMesh(mesh, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform);
					}
				}
			}
		}

		RenderPhysicsDebug(renderer, false);

		renderer->EndScene();
		/////////////////////////////////////////////////////////////////////

		// TODO: workaraund for Scene not being updated if SceneState is Edit (not Play), need to update audio listener position somewhere
		{
			const auto& camPosition = editorCamera.GetPosition();
			//? can't grab forward direction because of const qualifier, so have to convert manually here
			auto camDirection = glm::rotate(editorCamera.GetOrientation(), glm::vec3(0.0f, 0.0f, -1.0f));
			auto camUp = glm::rotate(editorCamera.GetOrientation(), glm::vec3(0.0f, 1.0f, 0.0f));
			Audio::Transform transform { camPosition, camDirection, camUp };

			MiniAudioEngine::Get().UpdateListenerPosition(transform);

			//? allow updating listener settings at runtime?
			//auto& audioListenerComponent = view.get(entity); 
		}


		{	//--- Update Audio Component (editor scene update) ---
			//====================================================

			auto view = m_Registry.view<AudioComponent>();

			std::vector<Entity> deadEntities;

			std::vector<SoundSourceUpdateData> updateData;
			updateData.reserve(view.size());

			for (auto entity : view)
			{
				Entity e = { entity, this };
				auto& audioComponent = e.GetComponent<AudioComponent>();

				// AutoDestroy flag is only set for "one-shot" sounds
				if (audioComponent.bAutoDestroy && audioComponent.bMarkedForDestroy)
				{
					deadEntities.push_back(e);
					continue;
				}

				auto transform = GetAudioTransform(GetWorldSpaceTransform(e));

				glm::vec3 velocity { 0.0f, 0.0f, 0.0f };
				updateData.emplace_back(SoundSourceUpdateData { e.GetUUID(),
					transform,
					velocity,
					audioComponent.VolumeMultiplier,
					audioComponent.PitchMultiplier });
			}

			//--- Submit values to AudioEngine to update associated sound sources ---
			//-----------------------------------------------------------------------
			MiniAudioEngine::Get().SubmitSourceUpdateData(updateData);

			for (int i = static_cast<int>(deadEntities.size()) - 1; i >= 0; i--)
			{
				// TODO: make sure we're only destroying spawned "one-shots"
				DestroyEntity(deadEntities[i]);
			}
		}

		// Render 2D
		if (renderer->GetFinalPassImage())
		{
			Ref<Renderer2D> renderer2D = renderer->GetRenderer2D();

			renderer2D->BeginScene(editorCamera.GetViewProjection(), editorCamera.GetViewMatrix());
			renderer2D->SetTargetRenderPass(renderer->GetExternalCompositeRenderPass());
			{
#if TODO_SPRITES
				auto group = m_Registry.group<TransformComponent>(entt::get<SpriteRenderer>);
				for (auto entity : group)
				{
					auto [transformComponent, spriteRendererComponent] = group.get<TransformComponent, SpriteRenderer>(entity);
					if (spriteRendererComponent.Texture)
					{
						Renderer2D::DrawQuad(transformComponent.Transform, spriteRendererComponent.Texture, spriteRendererComponent.TilingFactor);
					}
					else
					{
						Renderer2D::DrawQuad(transformComponent.Transform, spriteRendererComponent.Color);
					}
				}
#endif
				auto group = m_Registry.group<TransformComponent>(entt::get<TextComponent>);
				for (auto entity : group)
				{
					auto [transformComponent, textComponent] = group.get<TransformComponent, TextComponent>(entity);
					Entity e = { entity, this };
					auto font = Font::GetFontAssetForTextComponent(textComponent);
					renderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e), textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing, textComponent.Kerning);
				}
			}

			renderer2D->EndScene();
		}
	}

	void Scene::OnRenderSimulation(Ref<SceneRenderer> renderer, Timestep ts, const EditorCamera& editorCamera)
	{
		AL_PROFILE_FUNC();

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
			//Point Lights
			{
				auto pointLights = m_Registry.group<PointLightComponent>(entt::get<TransformComponent>);
				m_LightEnvironment.PointLights.resize(pointLights.size());
				uint32_t pointLightIndex = 0;
				for (auto e : pointLights)
				{
					Entity entity = { e, this };
					auto lightComponent = pointLights.get<PointLightComponent>(entity);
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
		}

		{
			auto lights = m_Registry.group<SkyLightComponent>(entt::get<TransformComponent>);
			if (lights.empty())
			{
				m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(), Renderer::GetBlackCubeTexture());
			}

			for (auto entity : lights)
			{
				auto skyLightComponent = lights.get<SkyLightComponent>(entity);
				if (!AssetManager::IsAssetHandleValid(skyLightComponent.SceneEnvironment) && skyLightComponent.DynamicSky)
				{
					Ref<TextureCube> preethamEnv = Renderer::CreatePreethamSky(skyLightComponent.TurbidityAzimuthInclination.x, skyLightComponent.TurbidityAzimuthInclination.y, skyLightComponent.TurbidityAzimuthInclination.z);
					skyLightComponent.SceneEnvironment = AssetManager::CreateMemoryOnlyAsset<Environment>(preethamEnv, preethamEnv);
				}
				m_Environment = AssetManager::GetAsset<Environment>(skyLightComponent.SceneEnvironment);
				m_EnvironmentIntensity = skyLightComponent.Intensity;
				m_SkyboxLod = skyLightComponent.Lod;
			}
		}

		renderer->SetScene(this);
		renderer->BeginScene({ static_cast<Camera>(editorCamera), editorCamera.GetViewMatrix(), editorCamera.GetNearClip(), editorCamera.GetFarClip(), editorCamera.GetVerticalFOV() });

		// Render Static Meshes
		{
			auto group = m_Registry.group<StaticMeshComponent>(entt::get<TransformComponent>);
			for (auto entity : group)
			{
				auto staticMeshComponent = group.get<StaticMeshComponent>(entity);
				if (AssetManager::IsAssetHandleValid(staticMeshComponent.StaticMesh))
				{
					auto staticMesh = AssetManager::GetAsset<StaticMesh>(staticMeshComponent.StaticMesh);
					if (!staticMesh->IsFlagSet(AssetFlag::Missing))
					{
						Entity e = { entity, this };
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e, true);
						
						if (SelectionManager::IsSelected(e.GetUUID()))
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
			auto view = m_Registry.view<MeshComponent>();
			for (auto entity : view)
			{
				auto meshComponent = view.get<MeshComponent>(entity);
				if (AssetManager::IsAssetHandleValid(meshComponent.Mesh))
				{
					auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh);
					if (mesh && !mesh->IsFlagSet(AssetFlag::Missing))
					{
						mesh->OnUpdate(ts);
						Entity e = { entity, this };
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e, true);

						if (SelectionManager::IsSelected(e.GetUUID()))
						{
							renderer->SubmitSelectedMesh(mesh, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform);
						}
						else
						{
							renderer->SubmitMesh(mesh, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform);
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
				auto group = m_Registry.group<TransformComponent>(entt::get<TextComponent>);
				for (auto entity : group)
				{
					auto textComponent = group.get<TextComponent>(entity);
					Entity e = { entity, this };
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

		const SceneRendererOptions::PhysicsColliderView colliderView = renderer->GetOptions().PhysicsColliderMode;

		if (colliderView == SceneRendererOptions::PhysicsColliderView::SelectedEntity)
		{
			if (SelectionManager::GetSelectionCount(SelectionContext::Scene) == 0) return;

			for (const auto entityID : SelectionManager::GetSelections(SelectionContext::Scene))
			{
				Entity entity = GetEntityWithUUID(entityID);

				if (entity.HasComponent<BoxColliderComponent>())
				{
					const Ref<StaticMesh> boxDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetBoxDebugMesh());
					glm::mat4 transform = GetWorldSpaceTransformMatrix(entity, runtime);
					const auto& collider = entity.GetComponent<BoxColliderComponent>();
					glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), collider.HalfSize * 2.0f);
					renderer->SubmitPhysicsStaticDebugMesh(boxDebugMesh, transform * colliderTransform);
				}

				if (entity.HasComponent<SphereColliderComponent>())
				{
					const Ref<StaticMesh> sphereDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetSphereDebugMesh());
					glm::mat4 transform = GetWorldSpaceTransformMatrix(entity, runtime);
					const auto& collider = entity.GetComponent<SphereColliderComponent>();
					glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), glm::vec3(collider.Radius * 2.0f));
					renderer->SubmitPhysicsStaticDebugMesh(sphereDebugMesh, transform * colliderTransform);
				}

				if (entity.HasComponent<CapsuleColliderComponent>())
				{
					const Ref<StaticMesh> capsuleDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetCapsuleDebugMesh());
					glm::mat4 transform = GetWorldSpaceTransformMatrix(entity, runtime);
					const auto& collider = entity.GetComponent<CapsuleColliderComponent>();
					glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), glm::vec3(collider.Radius * 2.0f, collider.Height, collider.Radius * 2.0f));
					renderer->SubmitPhysicsStaticDebugMesh(capsuleDebugMesh, transform * colliderTransform);
				}

				if (entity.HasComponent<MeshColliderComponent>())
				{
					glm::mat4 transform = GetWorldSpaceTransformMatrix(entity, runtime);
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
				const auto view = m_Registry.view<BoxColliderComponent>();
				const Ref<StaticMesh> boxDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetBoxDebugMesh());
				for (const auto entity : view)
				{
					Entity e = { entity, this };
					glm::mat4 transform = GetWorldSpaceTransformMatrix(e, runtime);
					const auto& collider = e.GetComponent<BoxColliderComponent>();
					glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), collider.HalfSize * 2.0f);
					renderer->SubmitPhysicsStaticDebugMesh(boxDebugMesh, transform * colliderTransform);
				}
			}

			{
				const auto view = m_Registry.view<SphereColliderComponent>();
				const Ref<StaticMesh> sphereDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetSphereDebugMesh());
				for (const auto entity : view)
				{
					Entity e = { entity, this };
					glm::mat4 transform = GetWorldSpaceTransformMatrix(e, runtime);
					const auto& collider = e.GetComponent<SphereColliderComponent>();
					glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), glm::vec3(collider.Radius * 2.0f));
					renderer->SubmitPhysicsStaticDebugMesh(sphereDebugMesh, transform * colliderTransform);
				}
			}

			{
				const auto view = m_Registry.view<CapsuleColliderComponent>();
				const Ref<StaticMesh> capsuleDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetCapsuleDebugMesh());
				for (const auto entity : view)
				{
					Entity e = { entity, this };
					glm::mat4 transform = GetWorldSpaceTransformMatrix(e, runtime);
					const auto& collider = e.GetComponent<CapsuleColliderComponent>();
					glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), glm::vec3(collider.Radius * 2.0f, collider.Height, collider.Radius * 2.0f));
					renderer->SubmitPhysicsStaticDebugMesh(capsuleDebugMesh, transform * colliderTransform);
				}
			}

			{
				const auto view = m_Registry.view<MeshColliderComponent>();
				for (const auto entity : view)
				{
					Entity e = { entity, this };
					glm::mat4 transform = GetWorldSpaceTransformMatrix(e, runtime);
					const auto& collider = e.GetComponent<MeshColliderComponent>();

					Ref<MeshColliderAsset> colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(collider.ColliderAsset);
					if (!colliderAsset)
						continue;

					Ref<Mesh> simpleDebugMesh = PhysicsSystem::GetMeshCache().GetDebugMesh(colliderAsset);
					if (simpleDebugMesh && colliderAsset->CollisionComplexity != ECollisionComplexity::UseComplexAsSimple)
						renderer->SubmitPhysicsDebugMesh(simpleDebugMesh, collider.SubmeshIndex, transform);

					Ref<StaticMesh> complexDebugMesh = PhysicsSystem::GetMeshCache().GetDebugStaticMesh(colliderAsset);
					if (complexDebugMesh && colliderAsset->CollisionComplexity != ECollisionComplexity::UseSimpleAsComplex)
						renderer->SubmitPhysicsStaticDebugMesh(complexDebugMesh, transform, false);
				}
			}
		}
	}

	void Scene::OnEvent(Event& e)
	{
	}

	// TODO: Is this deprecated???
<<<<<<< HEAD
	void Scene::OnRuntimeStart()
	{
		//AL_PROFILE_FUNC();

		//m_IsPlaying = true;
		//m_ShouldSimulate = true;

		//MiniAudioEngine::SetSceneContext(this);

		//Ref<Scene> _this = this;
		//Application::Get().DispatchEvent<ScenePreStartEvent, true>(_this);

		//GetPhysicsScene()->InitializeScene(this);

		//{	//--- Make sure we have an audio listener ---
		//	//===========================================

		//	// If no audio listeners were added by the user, create one on the main camera

		//	// TODO: make a user option to automatically set active listener to the main camera vs override

		//	// Main Camera should have listener component in case of fallback
		//	Entity mainCam = GetMainCameraEntity();
		//	Entity listener;

		//	auto view = m_Registry.view<AudioListenerComponent>();
		//	bool listenerFound = !view.empty();

		//	if (mainCam.m_EntityHandle != entt::null)
		//	{
		//		if (!mainCam.HasComponent<AudioListenerComponent>())
		//		{
		//			mainCam.AddComponent<AudioListenerComponent>();
		//		}
		//	}

		//	if (listenerFound)
		//	{
		//		for (auto entity : view)
		//		{
		//			listener = { entity, this };
		//			if (listener.GetComponent<AudioListenerComponent>().Active)
		//			{
		//				listenerFound = true;
		//				break;
		//			}
		//			listenerFound = false;
		//		}
		//	}

		//	// If found listener has not been set Active, fallback to using Main Camera
		//	if (!listenerFound)
		//	{
		//		listener = mainCam;
		//	}

		//	// Don't update position if we failed to get active listener and Main Camera
		//	if (listener.m_EntityHandle != entt::null)
		//	{
		//		// Initialize listener's position
		//		auto transform = GetAudioTransform(GetWorldSpaceTransform(listener));
		//		MiniAudioEngine::Get().UpdateListenerPosition(transform);

		//		auto& listenerComponent = listener.GetComponent<AudioListenerComponent>();
		//		MiniAudioEngine::Get().UpdateListenerConeAttenuation(listenerComponent.ConeInnerAngleInRadians,
		//			listenerComponent.ConeOuterAngleInRadians,
		//			listenerComponent.ConeOuterGain);
		//	}
		//}

		//{	//--- Initialize audio component sound positions ---
		//	//==================================================

		//	auto view = m_Registry.view<AudioComponent>();

		//	std::vector<SoundSourceUpdateData> updateData;
		//	updateData.reserve(view.size());

		//	for (auto entity : view)
		//	{
		//		auto& [audioComponent] = view.get(entity);

		//		Entity e = { entity, this };
		//		auto transform = GetAudioTransform(GetWorldSpaceTransform(e));

		//		glm::vec3 velocity{ 0.0f, 0.0f, 0.0f };
		//		updateData.emplace_back(SoundSourceUpdateData{ e.GetUUID(),
		//		transform,
		//		velocity,
		//		audioComponent.VolumeMultiplier,
		//		audioComponent.PitchMultiplier });
		//	}

		//	//--- Submit values to AudioEngine to update associated sound sources ---
		//	//-----------------------------------------------------------------------
		//	MiniAudioEngine::Get().SubmitSourceUpdateData(updateData);
		//}


		//m_IsPlaying = true;
		//m_ShouldSimulate = true;

		//Application::Get().DispatchEvent<ScenePostStartEvent, true>(_this);

		//// Now that the scene has initialized, we can start sounds marked to "play on awake"
		//// or the sounds that were deserialized in playing state (in the future).
		//MiniAudioEngine::OnRuntimePlaying(m_SceneID);
	}
=======
	// void Scene::OnRuntimeStart()
	// {
	// 	AL_PROFILE_FUNC();
	//
	// 	m_IsPlaying = true;
	// 	m_ShouldSimulate = true;
	//
	// 	MiniAudioEngine::SetSceneContext(this);
	//
	// 	Ref<Scene> _this = this;
	// 	Application::Get().DispatchEvent<ScenePreStartEvent, true>(_this);
	// 	
	// 	GetPhysicsScene()->InitializeScene(this);
	// 	
	// 	{	//--- Make sure we have an audio listener ---
	// 		//===========================================
	//
	// 		// If no audio listeners were added by the user, create one on the main camera
	//
	// 		// TODO: make a user option to automatically set active listener to the main camera vs override
	//
	// 		// Main Camera should have listener component in case of fallback
	// 		Entity mainCam = GetMainCameraEntity();
	// 		Entity listener;
	//
	// 		auto view = m_Registry.view<AudioListenerComponent>();
	// 		bool listenerFound = !view.empty();
	//
	// 		if (mainCam.m_EntityHandle != entt::null)
	// 		{
	// 			if (!mainCam.HasComponent<AudioListenerComponent>())
	// 			{
	// 				mainCam.AddComponent<AudioListenerComponent>();
	// 			}
	// 		}
	//
	// 		if (listenerFound)
	// 		{
	// 			for (auto entity : view)
	// 			{
	// 				listener = { entity, this };
	// 				if (listener.GetComponent<AudioListenerComponent>().Active)
	// 				{
	// 					listenerFound = true;
	// 					break;
	// 				}
	// 				listenerFound = false;
	// 			}
	// 		}
	//
	// 		// If found listener has not been set Active, fallback to using Main Camera
	// 		if (!listenerFound)
	// 		{
	// 			listener = mainCam;
	// 		}
	//
	// 		// Don't update position if we failed to get active listener and Main Camera
	// 		if (listener.m_EntityHandle != entt::null)
	// 		{
	// 			// Initialize listener's position
	// 			auto transform = GetAudioTransform(GetWorldSpaceTransform(listener));
	// 			MiniAudioEngine::Get().UpdateListenerPosition(transform);
	//
	// 			auto& listenerComponent = listener.GetComponent<AudioListenerComponent>();
	// 			MiniAudioEngine::Get().UpdateListenerConeAttenuation(listenerComponent.ConeInnerAngleInRadians,
	// 				listenerComponent.ConeOuterAngleInRadians,
	// 				listenerComponent.ConeOuterGain);
	// 		}
	// 	}
	//
	// 	{	//--- Initialize audio component sound positions ---
	// 		//==================================================
	//
	// 		auto view = m_Registry.view<AudioComponent>();
	//
	// 		std::vector<SoundSourceUpdateData> updateData;
	// 		updateData.reserve(view.size());
	//
	// 		for (auto entity : view)
	// 		{
	// 			auto& audioComponent = view.get(entity);
	//
	// 			Entity e = { entity, this };
	// 			auto transform = GetAudioTransform(GetWorldSpaceTransform(e));
	//
	// 			glm::vec3 velocity { 0.0f, 0.0f, 0.0f };
	// 			updateData.emplace_back(SoundSourceUpdateData { e.GetUUID(),
	// 			transform,
	// 			velocity,
	// 			audioComponent.VolumeMultiplier,
	// 			audioComponent.PitchMultiplier });
	// 		}
	//
	// 		//--- Submit values to AudioEngine to update associated sound sources ---
	// 		//-----------------------------------------------------------------------
	// 		MiniAudioEngine::Get().SubmitSourceUpdateData(updateData);
	// 	}
	//
	//
	// 	m_IsPlaying = true;
	// 	m_ShouldSimulate = true;
	//
	// 	Application::Get().DispatchEvent<ScenePostStartEvent, true>(_this);
	//
	// 	// Now that the scene has initialized, we can start sounds marked to "play on awake"
	// 	// or the sounds that were deserialized in playing state (in the future).
	// 	MiniAudioEngine::OnRuntimePlaying(m_SceneID);
	// }
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

	void Scene::OnRuntimeStop()
	{
		Ref<Scene> _this = this;
		Application::Get().DispatchEvent<ScenePreStopEvent, true>(_this);
		
		GetPhysicsScene()->Clear();
		MiniAudioEngine::SetSceneContext(nullptr);
		m_IsPlaying = false;
		m_ShouldSimulate = false;

		Application::Get().DispatchEvent<ScenePostStopEvent, true>(_this);
	}

	void Scene::OnSimulationStart()
	{
		Ref<Scene> _this = this;
		Application::Get().DispatchEvent<ScenePreStartEvent, true>(_this);
		
		GetPhysicsScene()->InitializeScene(this);

		m_ShouldSimulate = true;

		Application::Get().DispatchEvent<ScenePostStartEvent, true>(_this);
	}

	void Scene::OnSimulationStop()
	{
		Ref<Scene> _this = this;
		Application::Get().DispatchEvent<ScenePreStopEvent, true>(_this);

		GetPhysicsScene()->Clear();

		m_ShouldSimulate = false;

		Application::Get().DispatchEvent<ScenePostStopEvent, true>(_this);
	}

	void Scene::OnAudioComponentConstruct(entt::registry& registry, entt::entity entity)
	{
		const auto entityID = registry.get<IDComponent>(entity).ID;
		AL_CORE_ASSERT(m_EntityIDMap.contains(entityID));
		registry.get<AudioComponent>(entity).ParentHandle = entityID;
		MiniAudioEngine::Get().RegisterAudioComponent(m_EntityIDMap.at(entityID));
	}

	void Scene::OnAudioComponentDestroy(entt::registry& registry, entt::entity entity)
	{
		if (registry.all_of<IDComponent>(entity))
		{
			const auto entityID = registry.get<IDComponent>(entity).ID;
			MiniAudioEngine::Get().UnregisterAudioComponent(GetUUID(), entityID);
		}
	}

	void Scene::OnMeshColliderComponentConstruct(entt::registry& registry, entt::entity entity)
	{
		AL_PROFILE_FUNC();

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
	
	void Scene::SetViewportSize(uint32_t width, uint32_t height)
	{
		m_ViewportWidth = width;
		m_ViewportHeight = height;
	}

	Entity Scene::CreateEntity(const std::string& name)
	{
		return CreateChildEntity({}, name);
	}

	Entity Scene::CreateChildEntity(Entity parent, const std::string& name)
	{
		AL_PROFILE_FUNC();

		Entity entity = { m_Registry.create(), this };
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

	Entity Scene::CreateEntityWithID(const UUID& uuid, const std::string& name, bool runtimeMap)
	{
		AL_PROFILE_FUNC();

		Entity entity = { m_Registry.create(), this };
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

		SortEntities();

		return entity;
	}

	void Scene::SubmitToDestroyEntity(Entity entity)
	{
		const bool isValid = m_Registry.valid(entity);
		if (!isValid)
		{
			AL_CORE_WARN_TAG("Scene", "Trying to destroy invalid entity! entt={0}", static_cast<uint32_t>(entity));
			return;
		}

		SubmitPostUpdateFunc([entity]() { entity.m_Scene->DestroyEntity(entity); });
	}

	void Scene::DestroyEntity(Entity entity, bool excludeChildren, bool first)
	{
		AL_PROFILE_FUNC();

		if (entity.HasComponent<AudioComponent>())
		{
			MiniAudioEngine::Get().UnregisterAudioComponent(m_SceneID, entity.GetUUID());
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
		m_Registry.destroy(entity.m_EntityHandle);
		m_EntityIDMap.erase(id);

		SortEntities();
	}

	void Scene::ResetTransformsToMesh(Entity entity, bool resetChildren)
	{
		if (entity.HasComponent<MeshComponent>())
		{
			auto& mc = entity.GetComponent<MeshComponent>();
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
		auto components = srcRegistry.view<T>();
		for (auto srcEntity : components)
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
		//				need to duplicate the entire child heirarchy and basically reconstruct the entire RelationshipComponent from the ground up
		//CopyComponentIfExists<RelationshipComponent>(newEntity.m_EntityHandle, entity.m_EntityHandle, m_Registry);
		CopyComponentIfExists<MeshComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<StaticMeshComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<SpriteRendererComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<TextComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<RigidBodyComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<FixedJointComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<BoxColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<SphereColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<CapsuleColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<MeshColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<DirectionalLightComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<PointLightComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<SkyLightComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<AudioComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);
		CopyComponentIfExists<AudioListenerComponent>(newEntity.m_EntityHandle, m_Registry, entity.m_EntityHandle);

#if _DEBUG && 0
				// Check that nothing has been forgotten...
		bool foundAll = true;
		m_Registry.visit(entity, [&](entt::id_type type)
		{
			bool foundOne = false;
			m_Registry.visit(newEntity, [type, &foundOne](entt::id_type newType) { if (newType == type) foundOne = true; });
			foundAll = foundAll && foundOne;
		});
		AL_CORE_ASSERT(foundAll, "At least one component was not duplicated - have you missed a 'CopyComponentIfExists<>...'?");
#endif

		for (const auto childIds = entity.Children(); const auto childId : childIds)
		{
			Entity childDuplicate = DuplicateEntity(GetEntityWithUUID(childId));

			// At this point childDuplicate is a child of entity, we need to remove it from that entity
			UnparentEntity(childDuplicate, false);

			childDuplicate.SetParentUUID(newEntity.GetUUID());
			newEntity.Children().push_back(childDuplicate.GetUUID());
		}

		parentNewEntity(newEntity);

		return newEntity;
	}
	

	void Scene::BuildMeshEntityHierarchy(Entity parent, Ref<Mesh> mesh, const void* assimpScene, void* assimpNode, bool generateColliders)
	{
		const aiScene* aScene = static_cast<aiScene*>(const_cast<void*>(assimpScene));
		const aiNode* node = static_cast<aiNode*>(assimpNode);

		// Skip empty root node
		if (node == aScene->mRootNode && node->mNumMeshes == 0)
		{
			for (uint32_t i = 0; i < node->mNumChildren; i++)
			{
				BuildMeshEntityHierarchy(parent, mesh, assimpScene, node->mChildren[i], generateColliders);
			}

			return;
		}

		const glm::mat4 transform = Utils::Mat4FromAssimpMat4(node->mTransformation);
		const auto nodeName = node->mName.C_Str();

		Entity nodeEntity = CreateChildEntity(parent, nodeName);
		nodeEntity.Transform().SetTransform(transform);

		if (node->mNumMeshes == 1)
		{
			// Node == Mesh in this case
			uint32_t submeshIndex = node->mMeshes[0];
			nodeEntity.AddComponent<MeshComponent>(mesh->Handle, submeshIndex);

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
		else if (node->mNumMeshes > 1)
		{
			// Create one entity per child mesh, parented under node
			for (uint32_t i = 0; i < node->mNumMeshes; i++)
			{
				uint32_t submeshIndex = node->mMeshes[i];
				const auto meshName = aScene->mMeshes[submeshIndex]->mName.C_Str();

				Entity childEntity = CreateChildEntity(nodeEntity, meshName);

				childEntity.AddComponent<MeshComponent>(mesh->Handle, submeshIndex);

				if (generateColliders)
				{
					auto& colliderComponent = childEntity.AddComponent<MeshColliderComponent>();
					Ref<MeshColliderAsset> colliderAsset = PhysicsSystem::GetOrCreateColliderAsset(nodeEntity, colliderComponent);
					colliderComponent.ColliderAsset = colliderAsset->Handle;
					colliderComponent.SubmeshIndex = submeshIndex;
					colliderComponent.UseSharedShape = colliderAsset->AlwaysShareShape;
					childEntity.AddComponent<RigidBodyComponent>();
				}
			}

		}

		for (uint32_t i = 0; i < node->mNumChildren; i++)
		{
			BuildMeshEntityHierarchy(nodeEntity, mesh, assimpScene, node->mChildren[i], generateColliders);
		}
	}

	Entity Scene::InstantiateMesh(Ref<Mesh> mesh, bool generateColliders)
	{
		auto& assetData = AssetManager::GetMetadata(mesh->Handle);
		const Entity rootEntity = CreateEntity(assetData.FilePath.stem().string());
		const auto aScene = mesh->GetMeshSource()->m_Scene;
		BuildMeshEntityHierarchy(rootEntity, mesh, aScene, aScene->mRootNode, generateColliders);
		return rootEntity;
	}

	Entity Scene::GetEntityWithUUID(UUID id) const
	{
		AL_PROFILE_FUNC();
		AL_CORE_VERIFY(m_EntityIDMap.contains(id), "Invalid entity ID or entity doesn't exist in scene!");
		return m_EntityIDMap.at(id);
	}

	Entity Scene::TryGetEntityWithUUID(UUID id) const
	{
		AL_PROFILE_FUNC();
		if (const auto iter = m_EntityIDMap.find(id); iter != m_EntityIDMap.end()) return iter->second;
		return Entity{};
	}

	Entity Scene::TryGetEntityWithTag(const std::string& tag)
	{
		AL_PROFILE_FUNC();

		const auto entities = GetAllEntitiesWith<TagComponent>();
		for (const auto e : entities)
		{
			if (entities.get<TagComponent>(e).Tag == tag) return Entity(e, const_cast<Scene*>(this));
		}

		return Entity {};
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
		Math::DecomposeTransform(localTransform, transform.Translation, transform.Rotation, transform.Scale);
	}

	void Scene::ConvertToWorldSpace(Entity entity)
	{
		AL_PROFILE_FUNC();

		const Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());

		if (!parent) return;

		const glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
		auto& entityTransform = entity.Transform();
		Math::DecomposeTransform(transform, entityTransform.Translation, entityTransform.Rotation, entityTransform.Scale);
	}

	glm::mat4 Scene::GetWorldSpaceTransformMatrix(Entity entity, bool accountForActor)
	{
		AL_PROFILE_FUNC();

		if (accountForActor && entity.HasComponent<RigidBodyComponent>())
		{
			const auto& rigidBodyComponent = entity.GetComponent<RigidBodyComponent>();

			if (rigidBodyComponent.BodyType == RigidBodyComponent::Type::Dynamic) return entity.Transform().GetTransform();
		}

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
		Math::DecomposeTransform(transform, transformComponent.Translation, transformComponent.Rotation, transformComponent.Scale);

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
			if (TryGetEntityWithUUID(entity.GetParentUUID()))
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
			const Entity e = target->CreateEntityWithID(uuid, name, true);
			enttMap[uuid] = e.m_EntityHandle;
		}

		// 0x: This code is a bug generator:  what's the bet someone adds a component and forgets to update here...?
		//     TODO: come up with a more robust way of doing this.  At least ASSERT if something is missed.
		CopyComponent<TagComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<TransformComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<RelationshipComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<MeshComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<StaticMeshComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<DirectionalLightComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<PointLightComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<SkyLightComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<SpriteRendererComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<TextComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<RigidBodyComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<FixedJointComponent>(target->m_Registry, m_Registry, enttMap);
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

	Ref<Scene> Scene::GetScene(const UUID uuid)
	{
		if (s_ActiveScenes.contains(uuid)) return s_ActiveScenes.at(uuid);

		return {};
	}

	Ref<PhysicsScene> Scene::GetPhysicsScene() const
	{
		if (!m_Registry.all_of<PhysicsSceneComponent>(m_SceneEntity)) return nullptr;
		return m_Registry.get<PhysicsSceneComponent>(m_SceneEntity).World;
	}

	void Scene::OnSceneTransition(const std::string& scene)
	{
		if (m_OnSceneTransitionCallback)
			m_OnSceneTransitionCallback(scene);

		// Debug
		if (!m_OnSceneTransitionCallback)
		{
			AL_CORE_WARN("Cannot transition scene - no callback set!");
		}
	}

	Ref<Scene> Scene::CreateEmpty()
	{
		return Ref<Scene>::Create("Empty", false, false);
<<<<<<< HEAD
=======
	}

	template <typename TComponent>
	void Scene::CopyComponentFromScene(Entity dst, Ref<Scene> dstScene, Entity src, Ref<Scene> srcScene)
	{
		srcScene->CopyComponentIfExists<TComponent>(static_cast<entt::entity>(dst), dstScene->m_Registry, static_cast<entt::entity>(src));
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	}
}