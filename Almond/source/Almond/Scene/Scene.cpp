#include "alpch.h"
#include "Scene.h"

#include "Entity.h"

#include "Components.h"

#include "Almond/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphAsset.h"  // TODO (0x): need to separate prototype from the editor asset



#include "Almond/Core/Application.h"
#include "Almond/Core/Events/EditorEvents.h"

#include "Almond/Renderer/SceneRenderer.h"

#include "Almond/Asset/AssetManager.h"

#include "Almond/Renderer/Renderer2D.h"
#include "Almond/Physics/PhysicsSystem.h"
#include "Almond/Physics/PhysicsScene.h"
#include "Almond/Audio/AudioEngine.h"
#include "Almond/Audio/AudioComponent.h"

#include "Almond/Renderer/Renderer.h"

#include "Almond/Editor/SelectionManager.h"

#include "Almond/Debug/Profiler.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <assimp/scene.h>

#include "Almond/Core/Events/SceneEvents.h"

namespace Almond
{
    std::unordered_map<UUID, Scene *> s_ActiveScenes;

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
        glm::mat4 Mat4FromAIMatrix4x4(const aiMatrix4x4 &matrix);
    }

    // If this function becomes needed outside of Scene.cpp, then consider moving it to be a a constructor for AudioTransform.
    // That would couple Audio.h to Comopnents.h though, which is why I haven't done it that way.
    Audio::Transform GetAudioTransform(const TransformComponent &transformComponent)
    {
        auto rotation = transformComponent.GetRotation();
        return {
            transformComponent.Translation,
            rotation * glm::vec3(0.0f, 0.0f, -1.0f) /* orientation */,
            rotation * glm::vec3(0.0f, 1.0f, 0.0f) /* up */
        };
    }

    Scene::Scene(const std::string &name, bool isEditorScene, bool initalize) :
        m_Name(name), m_IsEditorScene(isEditorScene)
    {
        m_SceneEntity = m_Registry.create();
        m_Registry.emplace<SceneComponent>(m_SceneEntity, m_SceneID);
        s_ActiveScenes[m_SceneID] = this;

        if (!initalize)
            return;

        // entt construct/destroy signals
        // Components with signals registered here should be explicitly removed from the entity
        // in DestroyEntity() _before_ the entity is itself destroyed.  This ensures that the on_destroy()
        // handlers will be called before the entity is destroyed (in particular before the entity's
        // IDComponent and TransformComponent are destroyed)
        m_Registry.on_construct<MeshColliderComponent>().connect<&Scene::OnMeshColliderComponentConstruct>(this);

        // This might not be the the best way, but Audio Engine needs to keep track of all audio component
        // to have an easy way to lookup a component associated with active sound.
        m_Registry.on_construct<AudioComponent>().connect<&Scene::OnAudioComponentConstruct>(this);
        m_Registry.on_destroy<AudioComponent>().connect<&Scene::OnAudioComponentDestroy>(this);

        if (!m_IsEditorScene)
        {
            // RUNTIME ONLY
            m_Registry.on_construct<RigidBodyComponent>().connect<&Scene::OnRigidBodyComponentConstruct>(this);
            m_Registry.on_destroy<RigidBodyComponent>().connect<&Scene::OnRigidBodyComponentDestroy>(this);
        }
    }

    Scene::~Scene()
    {
        AL_CORE_ASSERT(!m_IsPlaying && !m_ShouldSimulate); // stop the scene before destroying it

        // NOTE(Peter): **VERY** ugly hack around SkyLight GPU leaks
        auto lights = m_Registry.group<SkyLightComponent>(entt::get<TransformComponent>);
        for (auto entity : lights)
        {
            auto [transformComponent, skyLightComponent] = lights.get<TransformComponent, SkyLightComponent>(entity);
            if (AssetManager::IsAssetHandleValid(skyLightComponent.SceneEnvironment) && skyLightComponent.DynamicSky)
                AssetManager::RemoveAsset(skyLightComponent.SceneEnvironment);
        }

        // Destroy all entities one by one rather than calling m_Registry.clear()
        // This ensures component on_destroy signals are fired in the correct order.
        // Note that the scene entity does not have an IDComponent, so it will not
        // be destroyed here.
        for (auto entity : GetAllEntitiesWith<IDComponent>())
        {
            DestroyEntity({entity, this}, true, false);
        }

        // Destroy anything that's left (should be just the scene entity)
        m_Registry.clear();

        m_Registry.on_construct<MeshColliderComponent>().disconnect(this);
        m_Registry.on_construct<AudioComponent>().disconnect(this);
        m_Registry.on_destroy<AudioComponent>().disconnect(this);
        if (!m_IsEditorScene)
        {
            // RUNTIME ONLY
            m_Registry.on_construct<RigidBodyComponent>().disconnect(this);
            m_Registry.on_destroy<RigidBodyComponent>().disconnect(this);
        }

        s_ActiveScenes.erase(m_SceneID);
        MiniAudioEngine::OnSceneDestruct(m_SceneID);
    }

    // Merge OnUpdate/Render into one function?
    void Scene::OnUpdateRuntime(Timestep ts)
    {
        AL_PROFILE_FUNC();

        ts = Timestep(ts * m_TimeScale);
        auto physicsScene = GetPhysicsScene();

        if (m_ShouldSimulate)
        {
            {
                Timer timer;
                physicsScene->Simulate(ts);
                m_PerformanceTimers.PhysicsStep = timer.ElapsedMillis();
            }

            if (m_IsPlaying)
            {
                for (auto &&fn : m_PostUpdateQueue)
                    fn();
                m_PostUpdateQueue.clear();
            }

            // Note (0x): It's an open question whether animation should happen before or after physics update.
            //            Most likely it needs to be both (some parts before, some parts after).
            UpdateAnimation(ts, true, nullptr);
        }

        {
            //--- Update Audio Listener ---
            //=============================


            // TODO: should probably store active listener handle somewhere
            //		and subscribe to destroy and created events to update the handle?

            AL_PROFILE_SCOPE("Scene::OnUpdate - Update Audio Listener");
            auto view = m_Registry.view<AudioListenerComponent>();
            Entity listener;
            for (auto entity : view)
            {
                Entity e = {entity, this};
                auto &listenerComponent = e.GetComponent<AudioListenerComponent>();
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
                listener = GetMainCameraEntity();
                if (listener.m_EntityHandle != entt::null)
                {
                    // If camera was changed or destroyed during Runtime, it might not have Listener Component (?)
                    if (!listener.HasComponent<AudioListenerComponent>())
                        listener.AddComponent<AudioListenerComponent>();

                    auto transform = GetAudioTransform(GetWorldSpaceTransform(listener));
                    MiniAudioEngine::Get().UpdateListenerPosition(transform);

                    auto &listenerComponent = listener.GetComponent<AudioListenerComponent>();
                    MiniAudioEngine::Get().UpdateListenerConeAttenuation(listenerComponent.ConeInnerAngleInRadians,
                                                                         listenerComponent.ConeOuterAngleInRadians,
                                                                         listenerComponent.ConeOuterGain);

                    if (physicsScene)
                    {
                        auto physicsActor = physicsScene->GetEntityBody(listener);
                        if (physicsActor && physicsActor->IsDynamic())
                            MiniAudioEngine::Get().UpdateListenerVelocity(physicsActor->GetLinearVelocity());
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

        {
            //--- Update Audio Components ---
            //===============================

            AL_PROFILE_SCOPE("Scene::OnUpdate - Update Audio Components");

            // 1. We need to handle entities that are no longer used by Audio Engine,
            // mainly the ones that were created for "fire and forge" audio events.
            const std::unordered_set<UUID> inactiveEntities = MiniAudioEngine::Get().GetInactiveEntities();
            for (const UUID entityID : inactiveEntities)
            {
                Entity entity = TryGetEntityWithUUID(entityID);
                if (entity == Entity{} || !entity.HasComponent<AudioComponent>())
                    continue;

                const auto &audioComponent = entity.GetComponent<AudioComponent>();

                // AutoDestroy flag is only set for "one-shot" sounds
                if (audioComponent.bAutoDestroy)
                    DestroyEntity(entityID);
            }

            auto view = m_Registry.view<AudioComponent>();

            std::vector<SoundSourceUpdateData> updateData;
            updateData.reserve(view.size());

            for (auto entity : view)
            {
                Entity e = {entity, this};
                auto &audioComponent = e.GetComponent<AudioComponent>();

                // 2. Update positions of associated sound sources
                auto transform = GetAudioTransform(GetWorldSpaceTransform(e));

                // 3. Update velocities of associated sound sources
                glm::vec3 velocity{0.0f, 0.0f, 0.0f};
                if (auto physicsActor = physicsScene->GetEntityBody(e))
                {
                    if (physicsActor->IsDynamic())
                        velocity = physicsActor->GetLinearVelocity();
                }

                updateData.emplace_back(SoundSourceUpdateData{
                    e.GetUUID(),
                    transform,
                    velocity,
                    audioComponent.VolumeMultiplier,
                    audioComponent.PitchMultiplier
                });
            }

            //--- Submit values to AudioEngine to update associated sound sources ---
            //-----------------------------------------------------------------------
            MiniAudioEngine::Get().SubmitSourceUpdateData(std::move(updateData));
        }
    }

    void Scene::OnUpdateEditor(Timestep ts)
    {
        AL_PROFILE_FUNC();
        UpdateAnimation(ts, false, [](void *, Identifier id)
        {
            AL_CONSOLE_LOG_INFO("Received animation event {}", static_cast<uint32_t>(id));
        });
    }

    void Scene::OnRenderRuntime(Ref<SceneRenderer> renderer)
    {
        AL_PROFILE_FUNC();

        /////////////////////////////////////////////////////////////////////
        // RENDER 3D SCENE
        /////////////////////////////////////////////////////////////////////
        Entity cameraEntity = GetMainCameraEntity();
        if (!cameraEntity)
        {
            AL_CORE_WARN_TAG("Scene", "Scene {} has no active camera", m_Name);
            return;
        }

        glm::mat4 cameraViewMatrix = inverse(GetWorldSpaceTransformMatrix(cameraEntity));
        AL_CORE_ASSERT(cameraEntity, "Scene does not contain any cameras!");
        SceneCamera &camera = cameraEntity.GetComponent<CameraComponent>();
        camera.SetViewportBounds(m_ViewportLeft, m_ViewportTop, m_ViewportRight, m_ViewportBottom);

        // Process lights
        {
            m_LightEnvironment = LightEnvironment();
            // Directional Lights	
            {
                auto lights = m_Registry.group<DirectionalLightComponent>(entt::get<TransformComponent>);
                uint32_t directionalLightIndex = 0;
                for (auto entity : lights)
                {
                    auto [transformComponent, lightComponent] = lights.get<
                        TransformComponent, DirectionalLightComponent>(entity);
                    glm::vec3 direction = -normalize(
                        glm::mat3(transformComponent.GetTransform()) * glm::vec3(1.0f));
                    AL_CORE_VERIFY(directionalLightIndex < LightEnvironment::MaxDirectionalLights,
                                   "More than {} directional lights in scene!", LightEnvironment::MaxDirectionalLights);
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
                        auto [transformComponent, lightComponent] = pointLights.get<
                            TransformComponent, PointLightComponent>(e);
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
                        auto [transformComponent, lightComponent] = spotLights.get<
                            TransformComponent, SpotLightComponent>(e);
                        auto transform = GetWorldSpaceTransform(entity);
                        glm::vec3 direction = normalize(
                            rotate(transform.GetRotation(), glm::vec3(1.0f, 0.0f, 0.0f)));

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
                auto [transformComponent, skyLightComponent] = lights.get<
                    TransformComponent, SkyLightComponent>(entity);
                if (!AssetManager::IsAssetHandleValid(skyLightComponent.SceneEnvironment) && skyLightComponent.
                    DynamicSky)
                {
                    Ref<TextureCube> preethamEnv = Renderer::CreatePreethamSky(
                        skyLightComponent.TurbidityAzimuthInclination.x,
                        skyLightComponent.TurbidityAzimuthInclination.y,
                        skyLightComponent.TurbidityAzimuthInclination.z);
                    skyLightComponent.SceneEnvironment = AssetManager::AddMemoryOnlyAsset(
                        Ref<Environment>::Create(preethamEnv, preethamEnv));
                }

                m_Environment = AssetManager::GetAssetAsync<Environment>(skyLightComponent.SceneEnvironment);
                m_EnvironmentIntensity = skyLightComponent.Intensity;
                m_SkyboxLod = skyLightComponent.Lod;
            }

            if (!m_Environment || lights.empty())
            {
                m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(),
                                                         Renderer::GetBlackCubeTexture());
                m_EnvironmentIntensity = 0.0f;
                m_SkyboxLod = 1.0f;
            }
        }

        renderer->SetScene(this);
        renderer->BeginScene({
            static_cast<Camera>(camera), cameraViewMatrix, camera.GetPerspectiveNearClip(), camera.GetPerspectiveFarClip(),
            camera.GetRadPerspectiveVerticalFOV()
        });

        // Render Static Meshes
        {
            auto entities = GetAllEntitiesWith<StaticMeshComponent>();
            for (auto entity : entities)
            {
                AL_PROFILE_SCOPE("Scene-SubmitStaticMesh");
                auto &staticMeshComponent = entities.get<StaticMeshComponent>(entity);
                if (!staticMeshComponent.Visible)
                    continue;

                if (auto staticMesh = AssetManager::GetAsset<StaticMesh>(staticMeshComponent.StaticMesh); staticMesh)
                {
                    if (auto meshSource = AssetManager::GetAsset<MeshSource>(staticMesh->GetMeshSource()); meshSource)
                    {
                        auto e = Entity(entity, this);
                        glm::mat4 transform = GetWorldSpaceTransformMatrix(e);
                        renderer->SubmitStaticMesh(staticMesh, meshSource, staticMeshComponent.MaterialTable,
                                                   transform);
                    }
                }
            }
        }

        // Render Dynamic Meshes
        {
            auto entities = GetAllEntitiesWith<SubmeshComponent>();
            for (auto entity : entities)
            {
                AL_PROFILE_SCOPE("Scene-SubmitDynamicMesh");
                auto meshComponent = entities.get<SubmeshComponent>(entity);
                if (!meshComponent.Visible)
                    continue;

                if (auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh); mesh)
                {
                    if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
                    {
                        auto e = Entity(entity, this);
                        glm::mat4 transform = GetWorldSpaceTransformMatrix(e);
                        renderer->SubmitMesh(mesh, meshSource, meshComponent.SubmeshIndex, meshComponent.MaterialTable,
                                             transform, GetModelSpaceBoneTransforms(
                                                 meshComponent.BoneEntityIds, meshSource));
                    }
                }
            }
        }

        RenderAnimationDebug(renderer, true);
        RenderPhysicsDebug(renderer, true);

        renderer->EndScene();
        /////////////////////////////////////////////////////////////////////
        // Render 2D
        if (renderer->GetFinalPassImage())
        {
            Ref<Renderer2D> renderer2D = renderer->GetRenderer2D();
            Ref<Renderer2D> screenSpaceRenderer2D = renderer->GetScreenSpaceRenderer2D();

            bool hasScreenSpaceTextEntities = false;
            bool hasScreenSpaceSpriteEntities = false;

            renderer2D->ResetStats();
            renderer2D->BeginScene(camera.GetProjectionMatrix() * cameraViewMatrix, cameraViewMatrix);
            renderer2D->SetTargetFramebuffer(renderer->GetExternalCompositeFramebuffer());
            {
                auto view = m_Registry.view<TransformComponent, SpriteRendererComponent>();
                for (auto entity : view)
                {
                    auto e = Entity(entity, this);
                    auto [transformComponent, spriteRendererComponent] = view.get<
                        TransformComponent, SpriteRendererComponent>(entity);

                    // Defer screen space elements to next pass
                    if (spriteRendererComponent.ScreenSpace)
                    {
                        hasScreenSpaceSpriteEntities = true;
                        continue;
                    }

                    if (spriteRendererComponent.Texture)
                    {
                        if (AssetManager::IsAssetHandleValid(spriteRendererComponent.Texture))
                        {
                            Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(spriteRendererComponent.Texture);
                            renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), texture,
                                                 spriteRendererComponent.TilingFactor,
                                                 spriteRendererComponent.Color, spriteRendererComponent.UVStart,
                                                 spriteRendererComponent.UVEnd);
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

                    // Defer screen space elements to next pass
                    if (textComponent.ScreenSpace)
                    {
                        hasScreenSpaceTextEntities = true;
                        continue;
                    }

                    auto e = Entity(entity, this);
                    auto font = Font::GetFontAssetForTextComponent(textComponent);
                    renderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e),
                                           textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing,
                                           textComponent.Kerning);
                }
            }

            // Save line width
            float lineWidth = renderer2D->GetLineWidth();

            // Debug Renderer
            {
                Ref<DebugRenderer> debugRenderer = renderer->GetDebugRenderer();
                auto &renderQueue = debugRenderer->GetRenderQueue();
                for (auto &&func : renderQueue)
                    func(renderer2D);

                debugRenderer->ClearRenderQueue();
            }

            renderer2D->EndScene();

            if (hasScreenSpaceTextEntities || hasScreenSpaceSpriteEntities)
            {
                // Render screen space elements
                screenSpaceRenderer2D->ResetStats();
                screenSpaceRenderer2D->BeginScene(renderer->GetScreenSpaceProjectionMatrix(), glm::mat4(1.0f));
                screenSpaceRenderer2D->SetTargetFramebuffer(renderer->GetExternalCompositeFramebuffer());

                if (hasScreenSpaceTextEntities)
                {
                    auto view = m_Registry.view<TransformComponent, TextComponent>();
                    for (auto entity : view)
                    {
                        auto [transformComponent, textComponent] = view.get<TransformComponent, TextComponent>(entity);
                        // Already rendered non-screenspace elements
                        if (!textComponent.ScreenSpace)
                            continue;

                        Entity e = Entity(entity, this);
                        auto font = Font::GetFontAssetForTextComponent(textComponent);

                        if (textComponent.DropShadow)
                        {
                            TransformComponent wsTransform = GetWorldSpaceTransform(e);
                            glm::mat4 scale = glm::scale(glm::mat4(1.0f), wsTransform.Scale);
                            glm::mat4 transformShadow = glm::translate(glm::mat4(1.0f),
                                                                       {wsTransform.Translation.x + textComponent.ShadowDistance,
                                                                        wsTransform.Translation.y - textComponent.
                                                                        ShadowDistance,
                                                                        wsTransform.Translation.z + 0.01f}) * scale;
                            screenSpaceRenderer2D->DrawString(textComponent.TextString, font, transformShadow,
                                                              textComponent.MaxWidth, textComponent.ShadowColor,
                                                              textComponent.LineSpacing, textComponent.Kerning);
                        }
                        screenSpaceRenderer2D->DrawString(textComponent.TextString, font,
                                                          GetWorldSpaceTransformMatrix(e), textComponent.MaxWidth,
                                                          textComponent.Color, textComponent.LineSpacing,
                                                          textComponent.Kerning);
                    }
                }

                if (hasScreenSpaceSpriteEntities)
                {
                    auto view = m_Registry.view<TransformComponent, SpriteRendererComponent>();
                    for (auto entity : view)
                    {
                        auto [transformComponent, spriteRendererComponent] = view.get<
                            TransformComponent, SpriteRendererComponent>(entity);

                        // Already rendered non-screenspace elements
                        if (!spriteRendererComponent.ScreenSpace)
                            continue;

                        Entity e = Entity(entity, this);
                        if (spriteRendererComponent.Texture)
                        {
                            if (AssetManager::IsAssetHandleValid(spriteRendererComponent.Texture))
                            {
                                Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(
                                    spriteRendererComponent.Texture);
                                screenSpaceRenderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), texture,
                                                                spriteRendererComponent.TilingFactor,
                                                                spriteRendererComponent.Color,
                                                                spriteRendererComponent.UVStart,
                                                                spriteRendererComponent.UVEnd);
                            }
                        }
                        else
                        {
                            screenSpaceRenderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e),
                                                            spriteRendererComponent.Color);
                        }
                    }
                }

                screenSpaceRenderer2D->EndScene();

                // Restore line width (in case it was changed)
                screenSpaceRenderer2D->SetLineWidth(lineWidth);
            }

            // Restore line width (in case it was changed)
            renderer2D->SetLineWidth(lineWidth);
        }
    }

    void Scene::OnRenderEditor(Ref<SceneRenderer> renderer, const EditorCamera &editorCamera)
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
                    if (directionalLightIndex >= LightEnvironment::MaxDirectionalLights)
                        break;

                    auto [transformComponent, lightComponent] = dirLights.get<
                        TransformComponent, DirectionalLightComponent>(entity);
                    glm::vec3 direction = -normalize(
                        glm::mat3(transformComponent.GetTransform()) * glm::vec3(1.0f));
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
                    auto [transformComponent, lightComponent] = pointLights.get<
                        TransformComponent, PointLightComponent>(entity);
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
                    auto [transformComponent, lightComponent] = spotLights.get<
                        TransformComponent, SpotLightComponent>(e);
                    auto transform = entity.HasComponent<RigidBodyComponent>()
                        ? entity.Transform()
                        : GetWorldSpaceTransform(entity);
                    glm::vec3 direction = normalize(
                        rotate(transform.GetRotation(), glm::vec3(1.0f, 0.0f, 0.0f)));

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
                auto [transformComponent, skyLightComponent] = lights.get<
                    TransformComponent, SkyLightComponent>(entity);

                if (!AssetManager::IsAssetHandleValid(skyLightComponent.SceneEnvironment) && skyLightComponent.
                    DynamicSky)
                {
                    Ref<TextureCube> preethamEnv = Renderer::CreatePreethamSky(
                        skyLightComponent.TurbidityAzimuthInclination.x,
                        skyLightComponent.TurbidityAzimuthInclination.y,
                        skyLightComponent.TurbidityAzimuthInclination.z);
                    skyLightComponent.SceneEnvironment = AssetManager::AddMemoryOnlyAsset(
                        Ref<Environment>::Create(preethamEnv, preethamEnv));
                }

                m_Environment = AssetManager::GetAssetAsync<Environment>(skyLightComponent.SceneEnvironment);

                m_EnvironmentIntensity = skyLightComponent.Intensity;
                m_SkyboxLod = skyLightComponent.Lod;
            }

            if (!m_Environment || lights.empty())
            {
                m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(),
                                                         Renderer::GetBlackCubeTexture());
                m_EnvironmentIntensity = 0.0f;
                m_SkyboxLod = 1.0f;
            }
        }

        renderer->SetScene(this);
        renderer->BeginScene({
            static_cast<Camera>(editorCamera), editorCamera.GetViewMatrix(), editorCamera.GetNearClip(),
            editorCamera.GetFarClip(),
            editorCamera.GetVerticalFOV()
        });

        // Render Static Meshes
        {
            auto entities = GetAllEntitiesWith<StaticMeshComponent>();
            for (auto entity : entities)
            {
                auto &staticMeshComponent = entities.get<StaticMeshComponent>(entity);
                if (!staticMeshComponent.Visible)
                    continue;

                if (AsyncAssetResult<StaticMesh> staticMeshResult = AssetManager::GetAssetAsync<StaticMesh>(
                    staticMeshComponent.StaticMesh))
                {
                    Ref<StaticMesh> staticMesh = staticMeshResult;
                    if (AsyncAssetResult<MeshSource> meshSourceResult = AssetManager::GetAssetAsync<MeshSource>(
                        staticMesh->GetMeshSource()))
                    {
                        Ref<MeshSource> meshSource = meshSourceResult;
                        auto e = Entity(entity, this);
                        glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

                        if (SelectionManager::IsEntityOrAncestorSelected(e))
                            renderer->SubmitSelectedStaticMesh(staticMesh, meshSource,
                                                               staticMeshComponent.MaterialTable, transform);
                        else
                            renderer->SubmitStaticMesh(staticMesh, meshSource, staticMeshComponent.MaterialTable,
                                                       transform);
                    }
                }
            }
        }

        // Render Dynamic Meshes
        {
            auto entities = GetAllEntitiesWith<SubmeshComponent>();
            for (auto entity : entities)
            {
                auto &meshComponent = entities.get<SubmeshComponent>(entity);
                if (!meshComponent.Visible)
                    continue;

                if (auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh); mesh)
                {
                    if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
                    {
                        auto e = Entity(entity, this);
                        glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

                        // TODO: Should we render (logically)
                        if (SelectionManager::IsEntityOrAncestorSelected(e))
                            renderer->SubmitSelectedMesh(mesh, meshSource, meshComponent.SubmeshIndex,
                                                         meshComponent.MaterialTable, transform,
                                                         GetModelSpaceBoneTransforms(
                                                             meshComponent.BoneEntityIds, meshSource));
                        else
                            renderer->SubmitMesh(mesh, meshSource, meshComponent.SubmeshIndex,
                                                 meshComponent.MaterialTable, transform,
                                                 GetModelSpaceBoneTransforms(meshComponent.BoneEntityIds, meshSource));
                    }
                }
            }
        }

        RenderAnimationDebug(renderer, true);
        RenderPhysicsDebug(renderer, false);

        renderer->EndScene();
        /////////////////////////////////////////////////////////////////////

        // TODO: workaround for Scene not being updated if SceneState is Edit (not Play), need to update audio listener position somewhere
        {
            const auto &camPosition = editorCamera.GetPosition();
            //? can't grab forward direction because of const qualifier, so have to convert manually here
            auto camDirection = rotate(editorCamera.GetOrientation(), glm::vec3(0.0f, 0.0f, -1.0f));
            auto camUp = rotate(editorCamera.GetOrientation(), glm::vec3(0.0f, 1.0f, 0.0f));
            Audio::Transform transform{camPosition, camDirection, camUp};

            MiniAudioEngine::Get().UpdateListenerPosition(transform);

            //? allow updating listener settings at ruSntime?
            //auto& audioListenerComponent = view.get(entity); 
        }


        {
            //--- Update Audio Component (editor scene update) ---
            //====================================================

            // 1st We need to handle entities that are no longer used by Audio Engine,
            // mainly the ones that were created for "fire and forge" audio events.
            const std::unordered_set<UUID> inactiveEntities = MiniAudioEngine::Get().GetInactiveEntities();
            for (const UUID entityID : inactiveEntities)
            {
                Entity entity = TryGetEntityWithUUID(entityID);
                if (entity == Entity{} || !entity.HasComponent<AudioComponent>())
                    continue;

                const auto &audioComponent = entity.GetComponent<AudioComponent>();

                // AutoDestroy flag is only set for "one-shot" sounds
                if (audioComponent.bAutoDestroy)
                    DestroyEntity(entityID);
            }

            auto view = m_Registry.view<AudioComponent>();

            std::vector<Entity> deadEntities;

            std::vector<SoundSourceUpdateData> updateData;
            updateData.reserve(view.size());

            for (auto entity : view)
            {
                Entity e = {entity, this};
                auto &audioComponent = e.GetComponent<AudioComponent>();

                auto transform = GetAudioTransform(GetWorldSpaceTransform(e));

                glm::vec3 velocity{0.0f, 0.0f, 0.0f};
                updateData.emplace_back(SoundSourceUpdateData{
                    e.GetUUID(),
                    transform,
                    velocity,
                    audioComponent.VolumeMultiplier,
                    audioComponent.PitchMultiplier
                });
            }

            //--- Submit values to AudioEngine to update associated sound sources ---
            //-----------------------------------------------------------------------
            MiniAudioEngine::Get().SubmitSourceUpdateData(std::move(updateData));
        }

        // Render 2D
        if (renderer->GetFinalPassImage())
        {
            Ref<Renderer2D> renderer2D = renderer->GetRenderer2D();
            Ref<Renderer2D> screenSpaceRenderer2D = renderer->GetScreenSpaceRenderer2D();

            renderer2D->ResetStats();
            renderer2D->BeginScene(editorCamera.GetViewProjection(), editorCamera.GetViewMatrix());
            renderer2D->SetTargetFramebuffer(renderer->GetExternalCompositeFramebuffer());

            bool hasScreenSpaceEntities = false;
            {
                auto view = m_Registry.view<TransformComponent, SpriteRendererComponent>();
                for (auto entity : view)
                {
                    auto e = Entity(entity, this);
                    auto [transformComponent, spriteRendererComponent] = view.get<
                        TransformComponent, SpriteRendererComponent>(entity);
                    if (spriteRendererComponent.Texture)
                    {
                        if (AssetManager::IsAssetHandleValid(spriteRendererComponent.Texture))
                        {
                            Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(spriteRendererComponent.Texture);
                            renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), texture,
                                                 spriteRendererComponent.TilingFactor,
                                                 spriteRendererComponent.Color, spriteRendererComponent.UVStart,
                                                 spriteRendererComponent.UVEnd);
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

                    // Defer screen space elements to next pass
                    if (textComponent.ScreenSpace)
                    {
                        hasScreenSpaceEntities = true;
                        continue;
                    }

                    auto e = Entity(entity, this);
                    auto font = Font::GetFontAssetForTextComponent(textComponent);
                    renderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e),
                                           textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing,
                                           textComponent.Kerning);
                }
            }

            // Save line width
            float lineWidth = renderer2D->GetLineWidth();

            // Debug Renderer
            {
                Ref<DebugRenderer> debugRenderer = renderer->GetDebugRenderer();
                auto &renderQueue = debugRenderer->GetRenderQueue();
                for (auto &&func : renderQueue)
                    func(renderer2D);

                debugRenderer->ClearRenderQueue();
            }

            renderer2D->EndScene();
            // Restore line width (in case it was changed)
            renderer2D->SetLineWidth(lineWidth);

            if (hasScreenSpaceEntities)
            {
                // Render screen space elements
                screenSpaceRenderer2D->ResetStats();
                screenSpaceRenderer2D->BeginScene(renderer->GetScreenSpaceProjectionMatrix(), glm::mat4(1.0f));
                screenSpaceRenderer2D->SetTargetFramebuffer(renderer->GetExternalCompositeFramebuffer());

                {
                    auto group = m_Registry.group<TransformComponent>(entt::get<TextComponent>);
                    for (auto entity : group)
                    {
                        auto [transformComponent, textComponent] = group.get<TransformComponent, TextComponent>(entity);
                        // Already rendered non-screenspace elements
                        if (!textComponent.ScreenSpace)
                            continue;

                        auto e = Entity(entity, this);
                        auto font = Font::GetFontAssetForTextComponent(textComponent);

                        if (textComponent.DropShadow)
                        {
                            glm::mat4 scale = glm::scale(glm::mat4(1.0f), transformComponent.Scale);
                            glm::mat4 transformShadow = translate(glm::mat4(1.0f), {
                                                                      transformComponent.Translation.x +
                                                                      textComponent.ShadowDistance,
                                                                      transformComponent.Translation.y -
                                                                      textComponent.ShadowDistance,
                                                                      transformComponent.Translation.z + 0.01f
                                                                  }) * scale;
                            screenSpaceRenderer2D->DrawString(textComponent.TextString, font, transformShadow,
                                                              textComponent.MaxWidth, textComponent.ShadowColor,
                                                              textComponent.LineSpacing, textComponent.Kerning);
                        }
                        screenSpaceRenderer2D->DrawString(textComponent.TextString, font,
                                                          transformComponent.GetTransform(), textComponent.MaxWidth,
                                                          textComponent.Color, textComponent.LineSpacing,
                                                          textComponent.Kerning);
                    }
                }

                screenSpaceRenderer2D->EndScene();

                // Restore line width (in case it was changed)
                screenSpaceRenderer2D->SetLineWidth(lineWidth);
            }
        }
    }

    void Scene::OnRenderSimulation(Ref<SceneRenderer> renderer, const EditorCamera &editorCamera)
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
                    auto [transformComponent, lightComponent] = dirLights.get<
                        TransformComponent, DirectionalLightComponent>(entity);
                    glm::vec3 direction = -normalize(
                        glm::mat3(transformComponent.GetTransform()) * glm::vec3(1.0f));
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
                    auto [transformComponent, lightComponent] = pointLights.get<
                        TransformComponent, PointLightComponent>(entity);
                    auto transform = entity.HasComponent<RigidBodyComponent>()
                        ? entity.Transform()
                        : GetWorldSpaceTransform(entity);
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
                    auto [transformComponent, lightComponent] = spotLights.get<
                        TransformComponent, SpotLightComponent>(e);
                    auto transform = entity.HasComponent<RigidBodyComponent>()
                        ? entity.Transform()
                        : GetWorldSpaceTransform(entity);
                    glm::vec3 direction = normalize(
                        rotate(transform.GetRotation(), glm::vec3(1.0f, 0.0f, 0.0f)));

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
                m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(),
                                                         Renderer::GetBlackCubeTexture());

            for (auto entity : lights)
            {
                auto [transformComponent, skyLightComponent] = lights.get<
                    TransformComponent, SkyLightComponent>(entity);
                if (!AssetManager::IsAssetHandleValid(skyLightComponent.SceneEnvironment) && skyLightComponent.
                    DynamicSky)
                {
                    Ref<TextureCube> preethamEnv = Renderer::CreatePreethamSky(
                        skyLightComponent.TurbidityAzimuthInclination.x,
                        skyLightComponent.TurbidityAzimuthInclination.y,
                        skyLightComponent.TurbidityAzimuthInclination.z);
                    skyLightComponent.SceneEnvironment = AssetManager::AddMemoryOnlyAsset(
                        Ref<Environment>::Create(preethamEnv, preethamEnv));
                }
                m_Environment = AssetManager::GetAsset<Environment>(skyLightComponent.SceneEnvironment);
                m_EnvironmentIntensity = skyLightComponent.Intensity;
                m_SkyboxLod = skyLightComponent.Lod;
            }

            if (!m_Environment)
            {
                m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(),
                                                         Renderer::GetBlackCubeTexture());
                m_EnvironmentIntensity = 0.0f;
                m_SkyboxLod = 1.0f;
            }
        }

        renderer->SetScene(this);
        renderer->BeginScene({
            static_cast<Camera>(editorCamera), editorCamera.GetViewMatrix(), editorCamera.GetNearClip(), editorCamera.GetFarClip(),
            editorCamera.GetVerticalFOV()
        });

        // Render Static Meshes
        {
            auto entities = GetAllEntitiesWith<StaticMeshComponent>();
            for (auto entity : entities)
            {
                auto &staticMeshComponent = entities.get<StaticMeshComponent>(entity);
                if (!staticMeshComponent.Visible)
                    continue;

                if (auto staticMesh = AssetManager::GetAsset<StaticMesh>(staticMeshComponent.StaticMesh); staticMesh)
                {
                    if (auto meshSource = AssetManager::GetAsset<MeshSource>(staticMesh->GetMeshSource()); meshSource)
                    {
                        auto e = Entity(entity, this);
                        glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

                        if (SelectionManager::IsEntityOrAncestorSelected(e))
                            renderer->SubmitSelectedStaticMesh(staticMesh, meshSource,
                                                               staticMeshComponent.MaterialTable, transform);
                        else
                            renderer->SubmitStaticMesh(staticMesh, meshSource, staticMeshComponent.MaterialTable,
                                                       transform);
                    }
                }
            }
        }

        // Render Dynamic Meshes
        {
            auto entities = GetAllEntitiesWith<SubmeshComponent>();
            for (auto entity : entities)
            {
                auto &meshComponent = entities.get<SubmeshComponent>(entity);
                if (!meshComponent.Visible)
                    continue;

                if (auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh); mesh)
                {
                    if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
                    {
                        auto e = Entity(entity, this);
                        glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

                        if (SelectionManager::IsEntityOrAncestorSelected(e))
                            renderer->SubmitSelectedMesh(mesh, meshSource, meshComponent.SubmeshIndex,
                                                         meshComponent.MaterialTable, transform,
                                                         GetModelSpaceBoneTransforms(
                                                             meshComponent.BoneEntityIds, meshSource));
                        else
                            renderer->SubmitMesh(mesh, meshSource, meshComponent.SubmeshIndex,
                                                 meshComponent.MaterialTable, transform,
                                                 GetModelSpaceBoneTransforms(meshComponent.BoneEntityIds, meshSource));
                    }
                }
            }
        }

        RenderAnimationDebug(renderer, true);
        RenderPhysicsDebug(renderer, true);

        renderer->EndScene();

        // Render 2D
        if (renderer->GetFinalPassImage())
        {
            Ref<Renderer2D> renderer2D = renderer->GetRenderer2D();
            Ref<Renderer2D> screenSpaceRenderer2D = renderer->GetScreenSpaceRenderer2D();

            bool hasScreenSpaceEntities = false;

            renderer2D->ResetStats();
            renderer2D->BeginScene(editorCamera.GetViewProjection(), editorCamera.GetViewMatrix());
            renderer2D->SetTargetFramebuffer(renderer->GetExternalCompositeFramebuffer());
            {
                auto view = m_Registry.view<TransformComponent, SpriteRendererComponent>();
                for (auto entity : view)
                {
                    auto e = Entity(entity, this);
                    auto [transformComponent, spriteRendererComponent] = view.get<
                        TransformComponent, SpriteRendererComponent>(entity);
                    if (spriteRendererComponent.Texture)
                    {
                        if (AssetManager::IsAssetHandleValid(spriteRendererComponent.Texture))
                        {
                            Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(spriteRendererComponent.Texture);
                            renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), texture,
                                                 spriteRendererComponent.TilingFactor,
                                                 spriteRendererComponent.Color, spriteRendererComponent.UVStart,
                                                 spriteRendererComponent.UVEnd);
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

                    // Defer screen space elements to next pass
                    if (textComponent.ScreenSpace)
                    {
                        hasScreenSpaceEntities = true;
                        continue;
                    }

                    auto e = Entity(entity, this);
                    auto font = Font::GetFontAssetForTextComponent(textComponent);
                    renderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e),
                                           textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing,
                                           textComponent.Kerning);
                }
            }

            // Save line width
            float lineWidth = renderer2D->GetLineWidth();

            // Debug Renderer
            {
                Ref<DebugRenderer> debugRenderer = renderer->GetDebugRenderer();
                auto &renderQueue = debugRenderer->GetRenderQueue();
                for (auto &&func : renderQueue)
                    func(renderer2D);

                debugRenderer->ClearRenderQueue();
            }

            renderer2D->EndScene();

            if (hasScreenSpaceEntities)
            {
                // Render screen space elements
                screenSpaceRenderer2D->ResetStats();
                screenSpaceRenderer2D->BeginScene(renderer->GetScreenSpaceProjectionMatrix(), glm::mat4(1.0f));
                screenSpaceRenderer2D->SetTargetFramebuffer(renderer->GetExternalCompositeFramebuffer());

                {
                    auto group = m_Registry.group<TransformComponent>(entt::get<TextComponent>);
                    for (auto entity : group)
                    {
                        auto [transformComponent, textComponent] = group.get<TransformComponent, TextComponent>(entity);
                        // Already rendered non-screenspace elements
                        if (!textComponent.ScreenSpace)
                            continue;

                        auto e = Entity(entity, this);
                        auto font = Font::GetFontAssetForTextComponent(textComponent);

                        if (textComponent.DropShadow)
                        {
                            glm::mat4 scale = glm::scale(glm::mat4(1.0f), transformComponent.Scale);
                            glm::mat4 transformShadow = translate(glm::mat4(1.0f), {
                                                                      transformComponent.Translation.x +
                                                                      textComponent.ShadowDistance,
                                                                      transformComponent.Translation.y -
                                                                      textComponent.ShadowDistance,
                                                                      transformComponent.Translation.z + 0.01f
                                                                  }) * scale;
                            screenSpaceRenderer2D->DrawString(textComponent.TextString, font, transformShadow,
                                                              textComponent.MaxWidth, textComponent.ShadowColor,
                                                              textComponent.LineSpacing, textComponent.Kerning);
                        }
                        screenSpaceRenderer2D->DrawString(textComponent.TextString, font,
                                                          transformComponent.GetTransform(), textComponent.MaxWidth,
                                                          textComponent.Color, textComponent.LineSpacing,
                                                          textComponent.Kerning);
                    }
                }

                screenSpaceRenderer2D->EndScene();

                // Restore line width (in case it was changed)
                screenSpaceRenderer2D->SetLineWidth(lineWidth);
            }
        }
    }

    void Scene::RenderAnimationDebug(Ref<SceneRenderer> renderer, bool runtime)
    {
        if (!renderer->GetOptions().ShowAnimationDebug)
            return;

        if (SelectionManager::GetSelections(GetUUID()).empty())
            return;

        Ref<StaticMesh> boneDebugMesh = renderer->GetBoneDebugMesh();
        Ref<MeshSource> boneDebugMeshSource = renderer->GetBoneDebugMeshSource();

        for (UUID selectedEntityId : SelectionManager::GetSelections(GetUUID()))
        {
            const std::unordered_set<UUID> renderedEntities;
            Entity entity = GetEntityWithUUID(selectedEntityId);
            bool rendered = RenderSkeletonDebug(renderer, entity, boneDebugMesh, boneDebugMeshSource, renderedEntities,
                                                selectedEntityId);

            // Step up scene entity hierarchy until we successfully render some animation debug
            // In this way we will render the whole skeleton if, for example, the selected entity is a bone
            while (!rendered)
            {
                entity = entity.GetParent();
                if (!entity)
                    break;

                rendered = RenderSkeletonDebug(renderer, entity, boneDebugMesh, boneDebugMeshSource, renderedEntities,
                                               selectedEntityId);
            }
        }
    }

    bool Scene::RenderSkeletonDebug(Ref<SceneRenderer> renderer, Entity entity, Ref<StaticMesh> boneDebugMesh,
                                    Ref<MeshSource> boneDebugMeshSource, std::unordered_set<UUID> renderedEntities,
                                    UUID selectedEntityId)
    {
        if (renderedEntities.contains(entity.GetUUID()))
            return true;

        bool rendered = false;
        if (entity.HasComponent<SubmeshComponent>())
        {
            const auto &mc = entity.GetComponent<SubmeshComponent>();
            if (auto mesh = AssetManager::GetAsset<Mesh>(mc.Mesh); mesh)
            {
                if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
                {
                    rendered = true;
                    const Skeleton *skeleton = meshSource->GetSkeleton();
                    AL_CORE_ASSERT(skeleton->GetNumBones() == mc.BoneEntityIds.size());

                    std::vector renderedBone(skeleton->GetNumBones(), false);
                    for (uint32_t i = 0; i < skeleton->GetNumBones(); i++)
                    {
                        if (renderedBone[i])
                            continue;

                        Entity boneEntity = GetEntityWithUUID(mc.BoneEntityIds[i]);

                        TransformComponent boneTransform = GetWorldSpaceTransform(boneEntity);

#if 1
                        // Render each bone using the "bone debug mesh"
                        // (currently a sphere plus three lines representing the bone's transform
                        auto childBones = skeleton->GetChildBoneIndexes(i);
                        if (childBones.empty())
                        {
                            // render leaf bone at the same scale as parent bone, or at scale 1 if no parent
                            float scale = 1.0f;
                            uint32_t parentBoneIndex = skeleton->GetParentBoneIndex(i);
                            if (parentBoneIndex != Skeleton::NullIndex)
                            {
                                Entity parentBoneEntity = GetEntityWithUUID(mc.BoneEntityIds[parentBoneIndex]);
                                TransformComponent parentBoneTransform = GetWorldSpaceTransform(parentBoneEntity);
                                glm::vec3 direction = boneTransform.Translation - parentBoneTransform.Translation;
                                scale = glm::length(direction);
                                renderer->SubmitAnimationDebugMesh(boneDebugMesh, boneDebugMeshSource,
                                                                   glm::scale(boneTransform.GetTransform(),
                                                                              {scale, scale, scale}),
                                                                   (boneEntity.GetUUID() == selectedEntityId));
                            }
                        }
                        else
                        {
                            Entity firstChildBoneEntity = GetEntityWithUUID(mc.BoneEntityIds[childBones[0]]);
                            TransformComponent firstChildBoneTransform = GetWorldSpaceTransform(firstChildBoneEntity);
                            glm::vec3 direction = firstChildBoneTransform.Translation - boneTransform.Translation;
                            float scale = glm::length(direction);
                            if (scale > 0.0f)
                            {
                                renderer->SubmitAnimationDebugMesh(boneDebugMesh, boneDebugMeshSource,
                                                                   glm::scale(boneTransform.GetTransform(),
                                                                              {scale, scale, scale}),
                                                                   (boneEntity.GetUUID() == selectedEntityId));
                            }

                            renderedBone[i] = true;
                        }
                    }
#else
					// Render bones as simple lines (note for this to work, you also need to hack DrawLine to use the "on top" variant of the shader)
				    uint32_t parentBoneIndex = skeleton->GetParentBoneIndex(i);
					if (parentBoneIndex != Skeleton::NullIndex)
					{
					    Entity parentBoneEntity = GetEntityWithUUID(mc.BoneEntityIds[parentBoneIndex]);
					    TransformComponent parentBoneTransform = GetWorldSpaceTransform(parentBoneEntity);

					    renderer->GetDebugRenderer()->DrawLine(boneTransform.Translation, parentBoneTransform.Translation, glm::vec4{ 0.0f, 1.0f, 1.0f, 1.0f });
					    //// apply inverse bind and draw blue line back to result
					    //// can be used to visually check that the inverse bind matrices are correct.
					    //const auto& boneInfo = meshSource->GetBoneInfo(i);
					    //if (boneInfo.BoneIndex != Skeleton::NullIndex)
					    //{
					    //
					    //	auto offset = boneTransform.GetTransform() * boneInfo.InverseBindPose;
					    //	glm::vec3 translation;
					    //	glm::quat rotation;
					    //	glm::vec3 scale;
					    //	Math::DecomposeTransform(offset, translation, rotation, scale);
					    //
					    //	renderer->GetDebugRenderer()->DrawLine(boneTransform.Translation, translation, glm::vec4{ 0.0f, 0.0f, 1.0f, 1.0f });
					    //}
					}
					renderedBone[i] = true;
#endif
                }
            }
        }

        for (UUID childId : entity.Children())
        {
            Entity childEntity = GetEntityWithUUID(childId);
            rendered |= RenderSkeletonDebug(renderer, childEntity, boneDebugMesh, boneDebugMeshSource, renderedEntities,
                                            selectedEntityId);
        }

        if (rendered)
            renderedEntities.insert(entity.GetUUID());

        return rendered;
    }

    void Scene::RenderPhysicsDebug(Ref<SceneRenderer> renderer, bool runtime)
    {
        if (!renderer->GetOptions().ShowPhysicsColliders)
            return;

        auto submitBoxCollider = [this, &renderer](const Entity &entity, const Ref<Mesh> &mesh, const Ref<MeshSource> &meshSource)
        {
            glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
            const auto &collider = entity.GetComponent<BoxColliderComponent>();
            glm::mat4 colliderTransform = translate(glm::mat4(1.0), collider.Offset) * scale(
                glm::mat4(1.0f), collider.HalfSize * 2.0f);
            renderer->SubmitPhysicsStaticDebugMesh(mesh, meshSource, transform * colliderTransform);
        };

        auto submitSphereCollider = [this, &renderer](const Entity &entity, const Ref<Mesh> &mesh, const Ref<MeshSource> &meshSource)
        {
            glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
            const auto &collider = entity.GetComponent<SphereColliderComponent>();
            glm::mat4 colliderTransform = translate(glm::mat4(1.0), collider.Offset) * scale(
                glm::mat4(1.0f), glm::vec3(collider.Radius * 2.0f));
            renderer->SubmitPhysicsStaticDebugMesh(mesh, meshSource, transform * colliderTransform);
        };

        auto submitCapsuleCollider = [this, &renderer](const Entity &entity, const Ref<Mesh> &mesh, const Ref<MeshSource> &meshSource)
        {
            glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
            const auto &collider = entity.GetComponent<CapsuleColliderComponent>();
            glm::mat4 colliderTransform = translate(glm::mat4(1.0), collider.Offset) * scale(
                glm::mat4(1.0f), glm::vec3(collider.Radius * 2.0f, collider.HalfHeight * 2.0f, collider.Radius * 2.0f));
            renderer->SubmitPhysicsStaticDebugMesh(mesh, meshSource, transform * colliderTransform);
        };

        auto submitMeshCollider = [this, &renderer](const Entity &entity)
        {
            glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
            const auto &collider = entity.GetComponent<MeshColliderComponent>();

            if (Ref<MeshColliderAsset> colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(collider.ColliderAsset)
                ; colliderAsset)
            {
                bool isSimpleCollider = colliderAsset->CollisionComplexity != ECollisionComplexity::UseComplexAsSimple;
                if (Ref<Mesh> mesh = PhysicsSystem::GetMeshCache().GetDebugMesh(colliderAsset); mesh)
                {
                    if (Ref<MeshSource> meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource());
                        meshSource)
                    {
                        renderer->SubmitPhysicsDebugMesh(mesh, meshSource, collider.SubmeshIndex, transform,
                                                         isSimpleCollider);
                    }
                }

                if (Ref<StaticMesh> staticMesh = PhysicsSystem::GetMeshCache().GetDebugStaticMesh(colliderAsset);
                    staticMesh)
                {
                    if (Ref<MeshSource> meshSource = AssetManager::GetAsset<MeshSource>(staticMesh->GetMeshSource());
                        meshSource)
                    {
                        renderer->SubmitPhysicsStaticDebugMesh(staticMesh, meshSource, transform, isSimpleCollider);
                    }
                }
            }
        };

        SceneRendererOptions::PhysicsColliderView colliderView = renderer->GetOptions().PhysicsColliderMode;
        if (colliderView == SceneRendererOptions::PhysicsColliderView::SelectedEntity)
        {
            if (SelectionManager::GetSelectionCount(GetUUID()) == 0)
                return;

            for (auto entityID : SelectionManager::GetSelections(GetUUID()))
            {
                Entity entity = GetEntityWithUUID(entityID);

                if (entity.HasComponent<BoxColliderComponent>())
                {
                    if (Ref<Mesh> mesh = AssetManager::GetAsset<StaticMesh>(
                        PhysicsSystem::GetMeshCache().GetBoxDebugMesh()); mesh)
                    {
                        if (Ref<MeshSource> meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource());
                            meshSource)
                        {
                            submitBoxCollider(entity, mesh, meshSource);
                        }
                    }
                }

                if (entity.HasComponent<SphereColliderComponent>())
                {
                    if (Ref<Mesh> mesh = AssetManager::GetAsset<StaticMesh>(
                        PhysicsSystem::GetMeshCache().GetSphereDebugMesh()); mesh)
                    {
                        if (Ref<MeshSource> meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource());
                            meshSource)
                        {
                            submitSphereCollider(entity, mesh, meshSource);
                        }
                    }
                }

                if (entity.HasComponent<CapsuleColliderComponent>())
                {
                    if (Ref<Mesh> mesh = AssetManager::GetAsset<StaticMesh>(
                        PhysicsSystem::GetMeshCache().GetCapsuleDebugMesh()); mesh)
                    {
                        if (Ref<MeshSource> meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource());
                            meshSource)
                        {
                            submitCapsuleCollider(entity, mesh, meshSource);
                        }
                    }
                }

                if (entity.HasComponent<MeshColliderComponent>())
                {
                    submitMeshCollider(entity);
                }
            }
        }
        else
        {
            if (Ref<StaticMesh> boxDebugMesh = AssetManager::GetAsset<StaticMesh>(
                PhysicsSystem::GetMeshCache().GetBoxDebugMesh()); boxDebugMesh)
            {
                if (Ref<MeshSource> boxDebugMeshSource = AssetManager::GetAsset<MeshSource>(
                    boxDebugMesh->GetMeshSource()); boxDebugMeshSource)
                {
                    auto entities = GetAllEntitiesWith<BoxColliderComponent>();
                    for (auto entity : entities)
                    {
                        submitBoxCollider({entity, this}, boxDebugMesh, boxDebugMeshSource);
                    }
                }
            }

            if (Ref<StaticMesh> sphereDebugMesh = AssetManager::GetAsset<StaticMesh>(
                PhysicsSystem::GetMeshCache().GetSphereDebugMesh()); sphereDebugMesh)
            {
                if (Ref<MeshSource> sphereDebugMeshSource = AssetManager::GetAsset<MeshSource>(
                    sphereDebugMesh->GetMeshSource()); sphereDebugMeshSource)
                {
                    auto entities = GetAllEntitiesWith<SphereColliderComponent>();
                    for (auto entity : entities)
                    {
                        submitSphereCollider({entity, this}, sphereDebugMesh, sphereDebugMeshSource);
                    }
                }
            }

            if (Ref<StaticMesh> capsuleDebugMesh = AssetManager::GetAsset<StaticMesh>(
                PhysicsSystem::GetMeshCache().GetCapsuleDebugMesh()); capsuleDebugMesh)
            {
                if (Ref<MeshSource> capsuleDebugMeshSource = AssetManager::GetAsset<MeshSource>(
                    capsuleDebugMesh->GetMeshSource()); capsuleDebugMeshSource)
                {
                    auto entities = GetAllEntitiesWith<CapsuleColliderComponent>();
                    for (auto entity : entities)
                    {
                        submitCapsuleCollider({entity, this}, capsuleDebugMesh, capsuleDebugMeshSource);
                    }
                }
            }

            auto entities = GetAllEntitiesWith<MeshColliderComponent>();
            for (auto entity : entities)
            {
                submitMeshCollider({entity, this});
            }
        }
    }

    void Scene::OnEvent(Event &e)
    {
    }

    void Scene::OnRuntimeStart()
    {
        AL_PROFILE_FUNC();
        AL_CORE_INFO_TAG("Scene", "Starting scene {}", m_Name);

        m_IsPlaying = true;
        m_ShouldSimulate = true;

        MiniAudioEngine::SetSceneContext(this);

        Ref _this = this;
        Application::Get().DispatchEvent<ScenePreStartEvent, true>(_this);

        auto &physicsSceneComponent = m_Registry.emplace<PhysicsSceneComponent>(m_SceneEntity);
        physicsSceneComponent.PhysicsWorld = PhysicsSystem::CreatePhysicsScene(_this);
        {
            //--- Make sure we have an audio listener ---
            //===========================================

            // If no audio listeners were added by the user, create one on the main camera

            // TODO: make a user option to automatically set active listener to the main camera vs override

            // Main Camera should have listener component in case of fallback
            Entity mainCam = GetMainCameraEntity();
            Entity listener;

            auto view = m_Registry.view<AudioListenerComponent>();
            bool listenerFound = !view.empty();

            if (mainCam.m_EntityHandle != entt::null)
            {
                if (!mainCam.HasComponent<AudioListenerComponent>())
                    mainCam.AddComponent<AudioListenerComponent>();
            }

            if (listenerFound)
            {
                for (auto entity : view)
                {
                    listener = {entity, this};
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
                listener = mainCam;

            // Don't update position if we faild to get active listener and Main Camera
            if (listener.m_EntityHandle != entt::null)
            {
                // Initialize listener's position
                auto transform = GetAudioTransform(GetWorldSpaceTransform(listener));
                MiniAudioEngine::Get().UpdateListenerPosition(transform);

                auto &listenerComponent = listener.GetComponent<AudioListenerComponent>();
                MiniAudioEngine::Get().UpdateListenerConeAttenuation(listenerComponent.ConeInnerAngleInRadians,
                                                                     listenerComponent.ConeOuterAngleInRadians,
                                                                     listenerComponent.ConeOuterGain);
            }
        }

        {
            //--- Initialize audio component sound positions ---
            //==================================================

            auto view = m_Registry.view<AudioComponent>();

            std::vector<SoundSourceUpdateData> updateData;
            updateData.reserve(view.size());

            for (auto entity : view)
            {
                auto &audioComponent = view.get(entity);

                Entity e = {entity, this};
                auto transform = GetAudioTransform(GetWorldSpaceTransform(e));

                glm::vec3 velocity{0.0f, 0.0f, 0.0f};
                updateData.emplace_back(SoundSourceUpdateData{
                    e.GetUUID(),
                    transform,
                    velocity,
                    audioComponent.VolumeMultiplier,
                    audioComponent.PitchMultiplier
                });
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

        auto &physicsSceneComponent = m_Registry.get<PhysicsSceneComponent>(m_SceneEntity);
        physicsSceneComponent.PhysicsWorld->Destroy();
        physicsSceneComponent.PhysicsWorld = nullptr;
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

        auto &physicsSceneComponent = m_Registry.emplace<PhysicsSceneComponent>(m_SceneEntity);
        physicsSceneComponent.PhysicsWorld = PhysicsSystem::CreatePhysicsScene(_this);

        m_ShouldSimulate = true;

        physicsSceneComponent.PhysicsWorld->OnScenePostStart();

        Application::Get().DispatchEvent<ScenePostStartEvent, true>(_this);
    }

    void Scene::OnSimulationStop()
    {
        Ref _this = this;
        Application::Get().DispatchEvent<ScenePreStopEvent, true>(_this);

        auto &physicsSceneComponent = m_Registry.get<PhysicsSceneComponent>(m_SceneEntity);
        physicsSceneComponent.PhysicsWorld->Destroy();
        physicsSceneComponent.PhysicsWorld = nullptr;
        m_Registry.remove<PhysicsSceneComponent>(m_SceneEntity);

        m_ShouldSimulate = false;

        Application::Get().DispatchEvent<ScenePostStopEvent, true>(_this);
    }

    void Scene::OnAudioComponentConstruct(entt::registry &registry, entt::entity entity) const
    {
        auto entityID = registry.get<IDComponent>(entity).ID;
        AL_CORE_ASSERT(m_EntityIDMap.contains(entityID));
        registry.get<AudioComponent>(entity).ParentHandle = entityID;
        MiniAudioEngine::Get().OnAudibleEntityCreated(m_EntityIDMap.at(entityID));
    }

    void Scene::OnAudioComponentDestroy(entt::registry &registry, entt::entity entity)
    {
#if 0
		if (registry.has<IDComponent>(entity))
		{
			auto entityID = registry.get<IDComponent>(entity).ID;
			MiniAudioEngine::Get().OnAudioComponentDestroy(GetUUID(), entityID);
		}
#endif
    }

    void Scene::OnMeshColliderComponentConstruct(entt::registry &registry, entt::entity entity)
    {
        AL_PROFILE_FUNC();

        Entity e = {entity, this};
        auto &component = e.GetComponent<MeshColliderComponent>();
        if (AssetManager::IsAssetHandleValid(component.ColliderAsset))
            PhysicsSystem::GetOrCreateColliderAsset(e, component);
    }

    std::vector<glm::mat4> Scene::GetModelSpaceBoneTransforms(const std::vector<UUID> &boneEntityIds,
                                                              Ref<MeshSource> meshSource) const
    {
        std::vector<glm::mat4> boneTransforms(boneEntityIds.size());
        if (meshSource)
        {
            if (const auto skeleton = meshSource->GetSkeleton(); skeleton)
            {
                // Can get mismatches if user changes which mesh an entity refers to after the bone entities have been set up
                // TODO(0x): need a better way to handle the bone entities
                //AL_CORE_ASSERT(boneEntityIds.size() == skeleton.GetNumBones(), "Wrong number of boneEntityIds for mesh skeleton!");
                for (uint32_t i = 0; i < std::min(skeleton->GetNumBones(), static_cast<uint32_t>(boneEntityIds.size()));
                     ++i)
                {
                    auto boneEntity = TryGetEntityWithUUID(boneEntityIds[i]);
                    glm::mat4 localTransform = boneEntity
                        ? boneEntity.GetComponent<TransformComponent>().GetTransform()
                        : skeleton->GetRestPoseTransform(i);
                    auto parentIndex = skeleton->GetParentBoneIndex(i);
                    boneTransforms[i] = (parentIndex == Skeleton::NullIndex)
                        ? localTransform
                        : boneTransforms[parentIndex] * localTransform;
                }
            }
        }
        return boneTransforms;
    }

    void Scene::UpdateAnimation(Timestep ts, bool isRuntime,
                                AnimationGraph::AnimationGraph::HandleOutgoingEventFn *animationEventHandler)
    {
        AL_PROFILE_FUNC();

        auto view = GetAllEntitiesWith<AnimationComponent>();
        for (auto e : view)
        {
            Entity entity = {e, this};
            auto &anim = entity.GetComponent<AnimationComponent>();

            // If animation component has no AnimationGraph, or no bone entities then there is nothing to do
            if (anim.AnimationGraph && anim.BoneEntityIds.size() > 0)
            {
                anim.AnimationGraph->Process(ts);

                // Note: assumption here is that anim.BoneEntityIds[i] <=> AnimationGraph.Transform[i+1]  (0 being the artificial track for root transform)
                // So there is no need to look up the mapping of mesh -> joint index
                // index 0 is root motion
                // index 1 is fake root bone
                const Pose *pose = anim.AnimationGraph->GetPose();
                const auto *poseBoneTransforms = pose->GetBoneTransforms();
                AL_CORE_ASSERT(pose->NumBones >= anim.BoneEntityIds.size() + 1,
                               "Pose has fewer bones than expected! (expected at least: {0}, actual: {1})",
                               anim.BoneEntityIds.size() + 1, pose->NumBones);

                for (size_t i = 0; i < anim.BoneEntityIds.size(); ++i)
                {
                    if (auto boneTransformEntity = TryGetEntityWithUUID(anim.BoneEntityIds[i]))
                    {
                        // Note: we're assuming there is always a transform component
                        auto &transform = boneTransformEntity.GetComponent<TransformComponent>();
                        transform.Translation = poseBoneTransforms[i + 1].Translation;
                        transform.SetRotation(poseBoneTransforms[i + 1].Rotation);
                        transform.Scale = poseBoneTransforms[i + 1].Scale;
                    }
                }

                if (isRuntime)
                {
                    if (m_ShouldSimulate && entity.HasComponent<RigidBodyComponent>())
                    {
                        // 1. target entity is a physics character controller
                        //    => apply root motion to character pose
                        // Ref<CharacterController> controller = GetPhysicsScene()->GetCharacterController(entity);
                        // HZ_CORE_ASSERT(controller);
                        // {
                        //     const glm::vec3 displacement = anim.RootBoneTransform * pose->RootMotion.Translation;
                        //     controller->Move(displacement);
                        //     controller->Rotate(pose->RootMotion.Rotation);
                        // }
                    }
                    else
                    {
                        auto &tc = entity.Transform();
                        // 3. either we aren't simulating physics, or the target entity is not a physics body
                        //    => apply root motion directly to the target entity's transform
                        tc.Translation += anim.RootBoneTransform * pose->RootMotion.Translation;

                        // Setting rotation involves some expensive (and not necessarily robust) trignometry.
                        // Avoid it if the quaternion is identity.
                        if (!all(equal(pose->RootMotion.Rotation, glm::identity<glm::quat>(), glm::epsilon<float>())))
                            tc.SetRotation(tc.GetRotation() * pose->RootMotion.Rotation);
                    }
                }
                anim.AnimationGraph->HandleOutgoingEvents(nullptr, animationEventHandler);
            }
        }
    }

    void Scene::OnRigidBodyComponentConstruct(entt::registry &registry, entt::entity entity)
    {
        AL_PROFILE_FUNC();

        if (m_IsEditorScene)
            return;

        Entity e = {entity, this};

        if (auto physicsScene = GetPhysicsScene())
            physicsScene->DestroyBody(e);
    }

    void Scene::OnRigidBodyComponentDestroy(entt::registry &registry, entt::entity entity)
    {
        AL_PROFILE_FUNC();
        AL_CORE_ASSERT(!m_IsEditorScene);

        if (!m_IsPlaying)
        {
            // If the scene isn't playing, then there aren't any physics bodies to destroy
            return;
        }

        if (auto physicsScene = GetPhysicsScene())
        {
            physicsScene->DestroyBody({entity, this});
        }
    }

    void Scene::OnAssetReloaded(const AssetHandle &assetHandle)
    {
        // get the asset
        Ref<Asset> asset = AssetManager::GetAsset<Asset>(assetHandle);
        switch (asset->GetAssetType())
        {
        case AssetType::AnimationGraph:
        {
            OnAnimationGraphReloaded(assetHandle);
            break;
        }
        case AssetType::Skeleton:
        {
            OnSkeletonReloaded(assetHandle);
            break;
        }
        case AssetType::Animation:
        {
            OnAnimationReloaded(assetHandle);
            break;
        }
        case AssetType::Mesh:
        {
            OnMeshReloaded(assetHandle);
            break;
        }
        case AssetType::MeshSource:
        {
            OnMeshSourceReloaded(assetHandle);
            break;
        }
        }
    }


    void InstantiateAnimationGraph(Ref<AnimationGraphAsset> animationGraphAsset, AnimationComponent &anim)
    {
        auto oldGraph = anim.AnimationGraph;
        anim.AnimationGraph = animationGraphAsset->CreateInstance();

        // If graph compiled correctly, then it should always be possible to instantiate it.
        // If graph is unable to be instantiated, then it should not have compiled correctly.
        AL_CORE_ASSERT(anim.AnimationGraph, "Failed to instantiate AnimationGraph");

        // Attempt to copy over old graph input values to new graph.
        // New graph may not have the same inputs, and even if it does, the types may not match.
        if (oldGraph && anim.AnimationGraph)
        {
            for (auto [id, oldValue] : oldGraph->Ins)
            {
                try
                {
                    // TODO: array values!

                    auto newValue = anim.AnimationGraph->InValue(id);
                    if (oldValue.isBool() && newValue.isBool())
                        newValue.set(oldValue.getBool());
                    else if (oldValue.isInt32() && newValue.isInt32())
                        newValue.set(oldValue.getInt32());
                    else if (oldValue.isInt64() && newValue.isInt64())
                        newValue.set(oldValue.getInt64());
                    else if (oldValue.isFloat32() && newValue.isFloat32())
                        newValue.set(oldValue.getFloat32());
                    else if (oldValue.isFloat64() && newValue.isFloat64())
                        newValue.set(oldValue.getFloat64());
                    else if (oldValue.isString() && newValue.isString())
                        newValue.set(oldValue.getString());
                    else if (oldValue.isObjectWithClassName(type::type_name<glm::vec3>()) && newValue.
                        isObjectWithClassName(type::type_name<glm::vec3>()))
                    {
                        newValue.getObjectMemberAt(0).value.set(oldValue.getObjectMemberAt(0).value.getFloat32());
                        newValue.getObjectMemberAt(1).value.set(oldValue.getObjectMemberAt(1).value.getFloat32());
                        newValue.getObjectMemberAt(2).value.set(oldValue.getObjectMemberAt(2).value.getFloat32());
                    }
                }
                catch (const std::out_of_range &)
                {
                }
            }
        }
    }


    void Scene::OnAnimationGraphReloaded(AssetHandle handle)
    {
        auto view = GetAllEntitiesWith<AnimationComponent>();
        for (auto entity : view)
        {
            Entity e = {entity, this};
            auto &anim = e.GetComponent<AnimationComponent>();
            if (anim.AnimationGraphHandle == handle)
            {
                auto animationGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(anim.AnimationGraphHandle);
                if (
                    animationGraphAsset && animationGraphAsset->Prototype &&
                    (!anim.AnimationGraph || anim.AnimationGraph->ID != animationGraphAsset->Prototype->ID)
                )
                {
                    InstantiateAnimationGraph(animationGraphAsset, anim);

                    // we could have a different skeleton now, so we need to re-find the bone entities
                    anim.BoneEntityIds.clear();
                    if (anim.AnimationGraph)
                    {
                        anim.BoneEntityIds = FindBoneEntityIds(e, e, anim.AnimationGraph->GetSkeleton());
                    }
                    anim.RootBoneTransform = FindRootBoneTransform(e, anim.BoneEntityIds);
                }
            }
        }
    }

    void Scene::OnSkeletonReloaded(AssetHandle handle)
    {
        // Re-instantiate any animation graphs that refer to the reloaded Skeleton
        auto animatedEntities = GetAllEntitiesWith<AnimationComponent>();
        for (auto e : animatedEntities)
        {
            Entity entity = {e, this};
            auto &anim = entity.GetComponent<AnimationComponent>();
            if (auto animationGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(anim.AnimationGraphHandle))
            {
                if (animationGraphAsset->GetSkeletonHandle() == handle)
                {
                    InstantiateAnimationGraph(animationGraphAsset, anim);
                    if (anim.AnimationGraph)
                    {
                        anim.BoneEntityIds = FindBoneEntityIds(entity, entity, anim.AnimationGraph->GetSkeleton());
                    }
                    anim.RootBoneTransform = FindRootBoneTransform(entity, anim.BoneEntityIds);
                }
            }
        }
    }

    void Scene::OnAnimationReloaded(AssetHandle handle)
    {
        // Re-instantiate any animation graphs that refer to the reloaded Animation
        auto animatedEntities = GetAllEntitiesWith<AnimationComponent>();
        for (auto e : animatedEntities)
        {
            Entity entity = {e, this};
            auto &anim = entity.GetComponent<AnimationComponent>();
            if (auto animationGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(anim.AnimationGraphHandle))
            {
                auto animationHandles = animationGraphAsset->GetAnimationHandles();
                for (auto animationHandle : animationHandles)
                {
                    if (animationHandle == handle)
                    {
                        InstantiateAnimationGraph(animationGraphAsset, anim);
                        anim.RootBoneTransform = FindRootBoneTransform(entity, anim.BoneEntityIds);
                        break;
                    }
                }
            }
        }
    }

    void Scene::OnMeshReloaded(AssetHandle handle)
    {
        auto meshEntities = GetAllEntitiesWith<MeshComponent>();
        for (auto e : meshEntities)
        {
            Entity entity = {e, this};
            auto &mc = entity.GetComponent<MeshComponent>();
            if (auto mesh = AssetManager::GetAsset<Mesh>(mc.Mesh); mesh)
            {
                if (mesh->Handle == handle)
                {
                    RebuildMeshEntityHierarchy(entity);
                }
            }
        }
    }

    void Scene::OnMeshSourceReloaded(AssetHandle meshSourceHandle)
    {
        // Re-instantiate any animation graphs that refer to the reloaded MeshSource
        //
        // Note (0x): Reloading MeshSource will also trigger reload of the skeleton and animation assets,
        // and then we will re-instantiate the graph _again_ when those are reloaded.
        // The reloads happen asynchronously though, so we can never be really sure exactly when they are
        // going to happen, which makes it difficult to avoid re-instantiating the graph multiple times.
        // We could just set the graph instance to null here (and then rely on the other reloads to re-instantiate it),
        // but that will destroy any graph input values that the animation component has.
        // (they will be reset to their default values when the new instance is created).
        // For now, I think the annoyance of having the inputs reset to default outweighs re-instantiating 
        // the graph multiple times, so multiple re-instantiation is what we're doing.
        // Reload is infrequent enough that this is not really a big deal.
        auto animatedEntities = GetAllEntitiesWith<AnimationComponent>();
        for (auto e : animatedEntities)
        {
            Entity entity = {e, this};
            auto &anim = entity.GetComponent<AnimationComponent>();
            if (auto animationGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(anim.AnimationGraphHandle))
            {
                bool needsReinstantiation = false;
                bool needsBoneEntityRebuild = false;
                auto skeleton = AssetManager::GetAsset<SkeletonAsset>(animationGraphAsset->GetSkeletonHandle());
                if (skeleton && skeleton->GetMeshSource() == meshSourceHandle)
                {
                    needsReinstantiation = true;
                    needsBoneEntityRebuild = true;
                }
                else
                {
                    auto animationHandles = animationGraphAsset->GetAnimationHandles();
                    for (auto animationHandle : animationHandles)
                    {
                        auto animation = AssetManager::GetAsset<AnimationAsset>(animationHandle);
                        if (animation && ((animation->GetAnimationSource() == meshSourceHandle) || (animation->
                            GetSkeletonSource() == meshSourceHandle)))
                        {
                            needsReinstantiation = true;
                            break;
                        }
                    }
                }
                if (needsReinstantiation && needsBoneEntityRebuild)
                {
                    InstantiateAnimationGraph(animationGraphAsset, anim);
                    if (anim.AnimationGraph)
                    {
                        anim.BoneEntityIds = FindBoneEntityIds(entity, entity, anim.AnimationGraph->GetSkeleton());
                    }
                    anim.RootBoneTransform = FindRootBoneTransform(entity, anim.BoneEntityIds);
                }
            }
        }
    }

    void Scene::SetViewportBounds(uint32_t left, uint32_t top, uint32_t right, uint32_t bottom)
    {
        m_ViewportLeft = left;
        m_ViewportTop = top;
        m_ViewportRight = right;
        m_ViewportBottom = bottom;
    }

    Entity Scene::GetMainCameraEntity()
    {
        AL_PROFILE_FUNC();

        auto view = m_Registry.view<CameraComponent>();
        for (auto entity : view)
        {
            auto &comp = view.get<CameraComponent>(entity);
            if (comp.Primary)
            {
                AL_CORE_ASSERT(comp.Camera.GetOrthographicSize() || comp.Camera.GetDegPerspectiveVerticalFOV(),
                               "Camera is not fully initialized");
                return {entity, this};
            }
        }
        return {};
    }


    std::vector<UUID> Scene::GetAllChildren(const Entity &entity) const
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

    Entity Scene::CreateEntity(const std::string &name)
    {
        return CreateChildEntity({}, name);
    }

    Entity Scene::CreateChildEntity(const Entity &parent, const std::string &name)
    {
        AL_PROFILE_FUNC();

        auto entity = Entity{m_Registry.create(), this};
        auto &idComponent = entity.AddComponent<IDComponent>();
        idComponent.ID = {};

        entity.AddComponent<TransformComponent>();
        if (!name.empty())
            entity.AddComponent<TagComponent>(name);

        entity.AddComponent<RelationshipComponent>();

        if (parent)
            entity.SetParent(parent);

        m_EntityIDMap[idComponent.ID] = entity;

        SortEntities();

        return entity;
    }

    Entity Scene::CreateEntityWithID(const UUID &uuid, const std::string &name, bool shouldSort)
    {
        AL_PROFILE_FUNC();

        auto entity = Entity{m_Registry.create(), this};
        auto &idComponent = entity.AddComponent<IDComponent>();
        idComponent.ID = uuid;

        entity.AddComponent<TransformComponent>();
        if (!name.empty())
            entity.AddComponent<TagComponent>(name);

        entity.AddComponent<RelationshipComponent>();

        AL_CORE_ASSERT(!m_EntityIDMap.contains(uuid));
        m_EntityIDMap[uuid] = entity;

        if (shouldSort)
            SortEntities();

        return entity;
    }

    void Scene::SubmitToDestroyEntity(Entity entity)
    {
        bool isValid = m_Registry.valid(entity);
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

        if (!entity)
            return;

        // Destroy child entities (if relevant) before we start destroying this entity
        if (!excludeChildren)
        {
            // NOTE(Yan): don't make this a foreach loop because entt will move the children
            //            vector in memory as entities/components get deleted
            for (size_t i = 0; i < entity.Children().size(); i++)
            {
                auto childId = entity.Children()[i];
                Entity child = GetEntityWithUUID(childId);
                DestroyEntity(child, excludeChildren, false);
            }
        }

        // Call entity destroyed callback _before_ we start destroying this entity
        if (m_OnEntityDestroyedCallback)
            m_OnEntityDestroyedCallback(entity);

        UUID id = entity.GetUUID();

        if (SelectionManager::IsSelected(id))
            SelectionManager::Deselect(id);

        if (first)
        {
            if (auto parent = entity.GetParent(); parent)
                parent.RemoveChild(entity);
        }

        // Remove components for which there exist on_destroy handlers
        // This ensures that if the handlers rely on other entity components (in particular
        // the IDComponent and the TransformComponent), they can still access them.
        entity.RemoveComponentIfExists<AudioComponent>();
        entity.RemoveComponentIfExists<RigidBodyComponent>();

        m_Registry.destroy(entity.m_EntityHandle);
        m_EntityIDMap.erase(id);

        SortEntities();
    }

    void Scene::DestroyEntity(const UUID &entityID, bool excludeChildren, bool first)
    {
        auto it = m_EntityIDMap.find(entityID);
        if (it == m_EntityIDMap.end())
            return;

        DestroyEntity(it->second, excludeChildren, first);
    }

    void Scene::ResetTransformsToMesh(Entity entity, bool resetChildren)
    {
        if (entity.HasComponent<SubmeshComponent>())
        {
            auto &mc = entity.GetComponent<SubmeshComponent>();
            if (AssetManager::IsAssetHandleValid(mc.Mesh))
            {
                if (auto mesh = AssetManager::GetAsset<Mesh>(mc.Mesh); mesh)
                {
                    if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
                    {
                        const auto &submeshes = meshSource->GetSubmeshes();
                        if (mc.SubmeshIndex < submeshes.size())
                        {
                            entity.Transform().SetTransform(submeshes[mc.SubmeshIndex].LocalTransform);
                        }
                    }
                }
            }
        }

        if (resetChildren)
        {
            for (UUID childID : entity.Children())
            {
                Entity child = GetEntityWithUUID(childID);
                ResetTransformsToMesh(child, resetChildren);
            }
        }
    }

    template <typename T>
    static void CopyComponent(entt::registry &dstRegistry, entt::registry &srcRegistry,
                              const std::unordered_map<UUID, entt::entity> &enttMap)
    {
        auto srcEntities = srcRegistry.view<T>();
        for (auto srcEntity : srcEntities)
        {
            entt::entity destEntity = enttMap.at(srcRegistry.get<IDComponent>(srcEntity).ID);

            auto &srcComponent = srcRegistry.get<T>(srcEntity);
            auto &destComponent = dstRegistry.emplace_or_replace<T>(destEntity, srcComponent);
        }
    }

    Entity Scene::DuplicateEntity(Entity entity)
    {
        AL_PROFILE_FUNC();

        auto parentNewEntity = [&entity](Entity newEntity)
        {
            if (auto parent = entity.GetParent(); parent)
            {
                newEntity.SetParentUUID(parent.GetUUID());
                parent.Children().push_back(newEntity.GetUUID());
            }
        };

        Entity newEntity;
        if (entity.HasComponent<TagComponent>())
            newEntity = CreateEntity(entity.GetComponent<TagComponent>().Tag);
        else
            newEntity = CreateEntity();

        CopyComponentIfExists<TransformComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        // NOTE(Peter): We can't use this method for copying the RelationshipComponent since we
        //				need to duplicate the entire child hierarchy and basically reconstruct the entire RelationshipComponent from the ground up
        //CopyComponentIfExists<RelationshipComponent>(newEntity.m_EntityHandle, entity.m_EntityHandle, m_Registry);
        CopyComponentIfExists<MeshComponent>(newEntity.m_EntityHandle, m_Registry, entity);

        // TODO: (0x) When copying MeshTag, we should fix up the entity id
        CopyComponentIfExists<MeshTagComponent>(newEntity.m_EntityHandle, m_Registry, entity);

        CopyComponentIfExists<SubmeshComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<StaticMeshComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<AnimationComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<CameraComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<SpriteRendererComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<TextComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<RigidBodyComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<CompoundColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<BoxColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<SphereColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<CapsuleColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<MeshColliderComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<DirectionalLightComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<PointLightComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<SpotLightComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<SkyLightComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<AudioComponent>(newEntity.m_EntityHandle, m_Registry, entity);
        CopyComponentIfExists<AudioListenerComponent>(newEntity.m_EntityHandle, m_Registry, entity);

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

        if (newEntity.HasComponent<AnimationComponent>())
        {
            entity.m_Scene->DuplicateAnimationInstance(newEntity, entity);
        }

        auto childIds = entity.Children();
        // need to take a copy of children here, because the collection is mutated below
        for (auto childId : childIds)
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

    void Scene::BuildMeshEntityHierarchy(const Entity &parent, Ref<Mesh> mesh, const MeshNode &node)
    {
        Ref<MeshSource> meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource());

        // capture meshSource and nodes, so we don't have to keep getting them as we recurse
        std::function<void(Entity, const MeshNode &)> recurse = [&](Entity parent, const MeshNode &node)
        {
            // Note (0x): Skip "empty" root node where possible.  We do this because:
            // 1) Assimp forces a single root node and will insert one if the asset has multiple nodes at top level.
            //    We don't need or want this so remove it.
            // 2) It simplifies the entity hierarchy in Almond
            // 3) It's one less matrix multiplication that has to be done every time you
            //    need to calculate the world transform of an entity.
            //
            // "empty" means the node is not itself a mesh.
            //
            // Skipping an empty root node can only be done if:
            // - The root node's transform is identity
            // - OR neither the root node nor any of its immediate children are part of an animated mesh's skeleton
            //   (see comment below)
            //
            // When we skip the root node, we must still apply its transform to its children so that everything ends up
            // in the right place and the right size.
            // However, later on animation will apply its own transforms to the nodes.  The animation system has no way of knowing
            // that we've secretly fiddled with transforms here.  So animation will undo the application of skipped root node's
            // transform and will mess everything up.
            auto canSkipRoot = [meshSource](const MeshNode &node)
            {
                if (node.Submeshes.size() > 0)
                {
                    return false;
                }

                if (node.LocalTransform == glm::identity<glm::mat4>())
                {
                    return true;
                }

                if (auto *skeleton = meshSource->GetSkeleton(); skeleton && !skeleton->IsEmpty())
                {
                    if (node.Name == skeleton->GetBoneName(0))
                    {
                        return false;
                    }
                    for (uint32_t child : node.Children)
                    {
                        if (meshSource->GetNodes()[child].Name == skeleton->GetBoneName(0))
                        {
                            return false;
                        }
                    }
                }

                return true;
            };

            // Non-root nodes in the asset can be skipped if:
            // - They have no meshes attached
            // - AND they are not animated (i.e. are not part of the skeleton)
            // - AND they have no children with meshes or bones
            //
            // This is mainly useful for removing default "Camera" and "Light" nodes that Blender
            // may have added to the scene (and the user may have forgotten to exclude during export from Blender)
            std::function<bool(const MeshNode &)> canSkipNode = [&](const MeshNode &node)
            {
                if (node.Submeshes.size() > 0)
                {
                    return false;
                }

                if (auto *skeleton = meshSource->GetSkeleton(); skeleton && !skeleton->IsEmpty())
                {
                    if (std::ranges::find(skeleton->GetBoneNames(), node.Name) != skeleton->GetBoneNames().end())
                    {
                        return false;
                    }
                }

                for (uint32_t child : node.Children)
                {
                    if (!canSkipNode(meshSource->GetNodes()[child]))
                    {
                        return false;
                    }
                }

                return true;
            };

            const auto &nodes = meshSource->GetNodes();
            if (node.IsRoot() && canSkipRoot(node))
            {
                for (uint32_t child : node.Children)
                {
                    MeshNode childNode = nodes[child];
                    childNode.LocalTransform = node.LocalTransform * childNode.LocalTransform;
                    recurse(parent, childNode);
                }
                return;
            }

            if (!canSkipNode(node))
            {
                Entity nodeEntity = CreateChildEntity(parent, node.Name);
                nodeEntity.Transform().SetTransform(node.LocalTransform);
                nodeEntity.AddComponent<MeshTagComponent>(); // TODO: (0x) Add correct root entity id

                if (node.Submeshes.size() == 1)
                {
                    // Node == Mesh in this case
                    uint32_t submeshIndex = node.Submeshes[0];
                    auto &mc = nodeEntity.AddComponent<SubmeshComponent>(mesh->Handle, submeshIndex);

                    if (mesh->ShouldGenerateColliders())
                    {
                        auto &colliderComponent = nodeEntity.AddComponent<MeshColliderComponent>();
                        Ref<MeshColliderAsset> colliderAsset = PhysicsSystem::GetOrCreateColliderAsset(
                            nodeEntity, colliderComponent);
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

                        childEntity.AddComponent<MeshTagComponent>(); // TODO: (0x) Add correct root entity id
                        childEntity.AddComponent<SubmeshComponent>(mesh->Handle, submeshIndex);

                        if (mesh->ShouldGenerateColliders())
                        {
                            auto &colliderComponent = childEntity.AddComponent<MeshColliderComponent>();
                            Ref<MeshColliderAsset> colliderAsset = PhysicsSystem::GetOrCreateColliderAsset(
                                childEntity, colliderComponent);
                            colliderComponent.ColliderAsset = colliderAsset->Handle;
                            colliderComponent.SubmeshIndex = submeshIndex;
                            colliderComponent.UseSharedShape = colliderAsset->AlwaysShareShape;
                            childEntity.AddComponent<RigidBodyComponent>();
                        }
                    }
                }

                for (uint32_t child : node.Children)
                {
                    recurse(nodeEntity, nodes[child]);
                }
            }
        };

        recurse(parent, node);
    }


    Entity Scene::InstantiateMesh(Ref<Mesh> mesh)
    {
        auto assetData = Library::GetEditorAssetManager()->GetMetadata(mesh->Handle);
        Entity rootEntity = CreateEntity(assetData.FilePath.stem().string());
        rootEntity.AddComponent<MeshComponent>(mesh->Handle);
        if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
        {
            BuildMeshEntityHierarchy(rootEntity, mesh, meshSource->GetRootNode());
            BuildBoneEntityIds(rootEntity);
        }
        return rootEntity;
    }


    // Reparent any child entities that do not have the MeshTagComponent to the root entity.
    // This is used during mesh asset reload to preserve any non-mesh entities that may have
    // been added in to the scene entity hierarchy.
    void ReparentNonMeshChildren(Scene &context, Entity entity, Entity rootEntity)
    {
        auto childIds = entity.Children();
        for (auto childId : childIds)
        {
            Entity child = context.TryGetEntityWithUUID(childId);
            if (child && !child.HasComponent<MeshTagComponent>())
            {
                child.SetParent(rootEntity);
            }
            else
            {
                ReparentNonMeshChildren(context, child, rootEntity);
            }
        }
    }

    // Destroy any child entities that have the MeshTagComponent.
    // This is used during mesh asset reload to remove the old mesh entity hierarchy.
    void DestroyMeshChildren(Scene &context, Entity entity)
    {
        auto childIds = entity.Children();
        for (auto childId : childIds)
        {
            Entity child = context.TryGetEntityWithUUID(childId);
            if (child && child.HasComponent<MeshTagComponent>())
            {
                context.DestroyEntity(child);
            }
        }
    }


    void Scene::RebuildMeshEntityHierarchy(Entity rootEntity)
    {
        AL_CORE_ASSERT(rootEntity.HasComponent<MeshComponent>(),
                       "Attempted to RebuildMeshEntityHierarchy() for an entity that has no MeshComponent!");

        // The user may have added other entities in to the original mesh entity hierarchy
        // We reparent all of these to the root entity (so that subsequent Destroy... step does not destroy them)
        // Obviously this is not ideal, but I think it is a better solution than just destroying everything.
        // I thought about trying to restore the correct parents once we have re-built the mesh entity hierarchy,
        // but there is no reliable way to determine which entity in the new hierarchy corresponded to which entity
        // in the original hierarchy.  (matching on Tag is not sufficient)
        ReparentNonMeshChildren(*this, rootEntity, rootEntity);

        // Destroy and then re-create the mesh entity hierarchy
        DestroyMeshChildren(*this, rootEntity);

        auto &mc = rootEntity.GetComponent<MeshComponent>();
        if (auto mesh = AssetManager::GetAsset<Mesh>(mc.Mesh); mesh)
        {
            if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
            {
                BuildMeshEntityHierarchy(rootEntity, mesh, meshSource->GetRootNode());
                BuildBoneEntityIds(rootEntity);
            }
        }
    }


    Entity Scene::InstantiateStaticMesh(Ref<StaticMesh> mesh)
    {
        auto assetData = Library::GetEditorAssetManager()->GetMetadata(mesh->Handle);
        Entity rootEntity = CreateEntity(assetData.FilePath.stem().string());
        rootEntity.AddComponent<StaticMeshComponent>(mesh->Handle);
        const auto &meshMetadata = Library::GetEditorAssetManager()->GetMetadata(mesh->Handle);
        if (mesh->ShouldGenerateColliders())
        {
            auto &colliderComponent = rootEntity.AddComponent<MeshColliderComponent>();
            Ref<MeshColliderAsset> colliderAsset = PhysicsSystem::GetOrCreateColliderAsset(
                rootEntity, colliderComponent);
            colliderComponent.ColliderAsset = colliderAsset->Handle;
            colliderComponent.SubmeshIndex = 0;
            colliderComponent.UseSharedShape = colliderAsset->AlwaysShareShape;
            rootEntity.AddComponent<RigidBodyComponent>();
        }
        return rootEntity;
    }

    void Scene::BuildBoneEntityIds(const Entity &entity)
    {
        BuildMeshBoneEntityIds(entity, entity);

        // AnimationComponent may not be a direct child of the entity.
        // We must rebuild the animation component bone entity ids from the oldest ancestor
        Entity animationEntity = entity;
        Entity parent = entity.GetParent();
        while (parent)
        {
            if (parent.HasComponent<AnimationComponent>())
            {
                animationEntity = parent;
            }
            parent = parent.GetParent();
        }

        BuildAnimationBoneEntityIds(animationEntity, animationEntity);
    }

    void Scene::BuildMeshBoneEntityIds(Entity entity, Entity rootEntity)
    {
        if (auto mc = entity.TryGetComponent<SubmeshComponent>(); mc)
        {
            // note: we must re-lookup the Mesh asset (even when recursing into this function)
            //       because there is no guarantee that the child entities all refer to the same mesh
            if (auto mesh = AssetManager::GetAsset<Mesh>(mc->Mesh); mesh)
            {
                if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
                {
                    mc->BoneEntityIds = FindBoneEntityIds(entity, rootEntity, meshSource->GetSkeleton());
                }
            }
        }
        for (auto childId : entity.Children())
        {
            Entity child = GetEntityWithUUID(childId);
            BuildMeshBoneEntityIds(child, rootEntity);
        }
    }

    void Scene::BuildAnimationBoneEntityIds(Entity entity, Entity rootEntity)
    {
        if (auto anim = entity.TryGetComponent<AnimationComponent>(); anim && anim->AnimationGraph)
        {
            anim->BoneEntityIds = FindBoneEntityIds(entity, rootEntity, anim->AnimationGraph->GetSkeleton());
            anim->RootBoneTransform = FindRootBoneTransform(entity, anim->BoneEntityIds);
        }
        for (auto childId : entity.Children())
        {
            Entity child = GetEntityWithUUID(childId);
            BuildAnimationBoneEntityIds(child, rootEntity);
        }
    }

    std::vector<UUID> Scene::FindBoneEntityIds(Entity entity, Entity rootEntity, const Skeleton *skeleton)
    {
        std::vector<UUID> boneEntityIds;

        // given an entity, find descendant entities holding the transforms for the specified mesh's bones
        if (skeleton)
        {
            Entity rootParentEntity = rootEntity ? rootEntity.GetParent() : rootEntity;
            {
                auto boneNames = skeleton->GetBoneNames();
                boneEntityIds.reserve(boneNames.size());
                bool foundAtLeastOne = false;
                for (const auto &boneName : boneNames)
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
                        foundAtLeastOne = true;
                    else
                        boneEntityIds.emplace_back(0);
                }
                if (!foundAtLeastOne)
                    boneEntityIds.resize(0);
            }
        }
        return boneEntityIds;
    }

    glm::mat3 Scene::FindRootBoneTransform(const Entity &entity, const std::vector<UUID> &boneEntityIds)
    {
        // work out transform of animated root bone relative to entity
        if (boneEntityIds.empty())
        {
            return glm::identity<glm::mat3>();
        }
        glm::mat4 transform = glm::identity<glm::mat4>();
        if (auto rootBoneEntity = TryGetEntityWithUUID(boneEntityIds.front()))
        {
            auto parentEntity = rootBoneEntity.GetParent();
            while (parentEntity && parentEntity != entity)
            {
                transform = parentEntity.Transform().GetTransform() * transform;
                parentEntity = parentEntity.GetParent();
            }
        }
        // we only need the rotation and scale
        return glm::mat3{transform};
    }

    Entity Scene::GetEntityWithUUID(const UUID &id) const
    {
        //AL_PROFILE_FUNC();
        AL_CORE_VERIFY(m_EntityIDMap.contains(id),
                       "Invalid entity ID or entity doesn't exist in scene!");
        return m_EntityIDMap.at(id);
    }

    Entity Scene::TryGetEntityWithUUID(const UUID &id) const
    {
        //AL_PROFILE_FUNC();
        if (const auto iter = m_EntityIDMap.find(id); iter != m_EntityIDMap.end())
            return iter->second;
        return Entity{};
    }

    Entity Scene::TryGetEntityWithTag(const std::string &tag)
    {
        //AL_PROFILE_FUNC();
        auto entities = GetAllEntitiesWith<TagComponent>();
        for (auto e : entities)
        {
            if (entities.get<TagComponent>(e).Tag == tag)
                return Entity(e, this);
        }
        return Entity{};
    }

    Entity Scene::TryGetDescendantEntityWithTag(Entity entity, const std::string &tag)
    {
        //AL_PROFILE_FUNC();
        if (entity)
        {
            if (auto *tc = entity.TryGetComponent<TagComponent>(); tc && tc->Tag == tag)
                return entity;

            for (const auto childId : entity.Children())
            {
                if (Entity descendant = TryGetDescendantEntityWithTag(GetEntityWithUUID(childId), tag))
                    return descendant;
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

        Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());

        if (!parent)
            return;

        auto &transform = entity.Transform();
        glm::mat4 parentTransform = GetWorldSpaceTransformMatrix(parent);
        glm::mat4 localTransform = inverse(parentTransform) * transform.GetTransform();
        transform.SetTransform(localTransform);
    }

    void Scene::ConvertToWorldSpace(Entity entity)
    {
        AL_PROFILE_FUNC();

        Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());

        if (!parent)
            return;

        glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
        auto &entityTransform = entity.Transform();
        entityTransform.SetTransform(transform);
    }

    glm::mat4 Scene::GetWorldSpaceTransformMatrix(Entity entity)
    {
        AL_PROFILE_FUNC();

        glm::mat4 transform(1.0f);

        if (Entity parent = TryGetEntityWithUUID(entity.GetParentUUID()))
            transform = GetWorldSpaceTransformMatrix(parent);

        return transform * entity.Transform().GetTransform();
    }

    void Scene::SetWorldSpaceTransformMatrix(Entity entity, const glm::mat4 &transform)
    {
        AL_PROFILE_FUNC();

        Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());
        glm::mat4 parentTransform = parent ? GetWorldSpaceTransformMatrix(parent) : glm::mat4(1.0f);
        glm::mat4 localTransform = glm::inverse(parentTransform) * transform;
        entity.Transform().SetTransform(localTransform);
    }

    // TODO: Definitely cache this at some point
    TransformComponent Scene::GetWorldSpaceTransform(const Entity &entity)
    {
        AL_PROFILE_FUNC();

        glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
        TransformComponent transformComponent;
        transformComponent.SetTransform(transform);
        return transformComponent;
    }

    void Scene::SetWorldSpaceTransform(Entity entity, const TransformComponent &transform)
    {
        AL_PROFILE_FUNC();

        Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());
        glm::mat4 parentTransform = parent ? GetWorldSpaceTransformMatrix(parent) : glm::mat4(1.0f);
        glm::mat4 localTransform = glm::inverse(parentTransform) * transform.GetTransform();
        entity.Transform().SetTransform(localTransform);
    }

    void Scene::ParentEntity(Entity entity, Entity parent)
    {
        AL_PROFILE_FUNC();

        if (parent.IsDescendantOf(entity))
        {
            UnparentEntity(parent);

            if (Entity newParent = TryGetEntityWithUUID(entity.GetParentUUID()))
            {
                UnparentEntity(entity);
                ParentEntity(parent, newParent);
            }
        }
        else
        {
            if (Entity previousParent = TryGetEntityWithUUID(entity.GetParentUUID()))
                UnparentEntity(entity);
        }

        entity.SetParentUUID(parent.GetUUID());
        parent.Children().push_back(entity.GetUUID());

        ConvertToLocalSpace(entity);
    }

    void Scene::UnparentEntity(Entity entity, bool convertToWorldSpace)
    {
        AL_PROFILE_FUNC();

        Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());
        if (!parent)
            return;

        auto &parentChildren = parent.Children();
        std::erase(parentChildren, entity.GetUUID());

        if (convertToWorldSpace)
            ConvertToWorldSpace(entity);

        entity.SetParentUUID(0);
    }

    // Copy to runtime
    void Scene::CopyTo(Ref<Scene> &target)
    {
        AL_PROFILE_FUNC();

        target->m_Name = m_Name;

        // Environment
        target->m_Light = m_Light;
        target->m_LightMultiplier = m_LightMultiplier;

        target->m_Environment = m_Environment;
        target->m_SkyboxLod = m_SkyboxLod;

        std::unordered_map<UUID, entt::entity> enttMap;
        auto idComponents = m_Registry.view<IDComponent>();
        for (auto entity : idComponents)
        {
            auto uuid = m_Registry.get<IDComponent>(entity).ID;
            auto name = m_Registry.get<TagComponent>(entity).Tag;
            Entity e = target->CreateEntityWithID(uuid, name, /*shouldSort=*/false);
            enttMap[uuid] = e.m_EntityHandle;
        }

        // Sort IdComponent by by entity handle (which is essentially the order in which they were created)
        // This ensures a consistent ordering when iterating IdComponent (for example: when rendering scene hierarchy panel)
        target->SortEntities();

        CopyComponent<TagComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<TransformComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<RelationshipComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<MeshComponent>(target->m_Registry, m_Registry, enttMap);

        // TODO: (0x) When copying MeshTag, we should fix up the entity id
        CopyComponent<MeshTagComponent>(target->m_Registry, m_Registry, enttMap);

        CopyComponent<SubmeshComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<StaticMeshComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<AnimationComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<DirectionalLightComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<PointLightComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<SpotLightComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<SkyLightComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<CameraComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<SpriteRendererComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<TextComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<RigidBodyComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<CompoundColliderComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<BoxColliderComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<SphereColliderComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<CapsuleColliderComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<MeshColliderComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<AudioComponent>(target->m_Registry, m_Registry, enttMap);
        CopyComponent<AudioListenerComponent>(target->m_Registry, m_Registry, enttMap);

        target->m_ViewportLeft = m_ViewportLeft;
        target->m_ViewportTop = m_ViewportTop;
        target->m_ViewportRight = m_ViewportRight;
        target->m_ViewportBottom = m_ViewportBottom;

        // Each entity with an animation component needs to be given its own
        // independent instance of the animation graph.
        // Otherwise things that happen in runtime scene animation graphs will propagate
        // back to the editor scene animation graphs.
        for (auto src : m_Registry.view<AnimationComponent>())
        {
            auto dest = enttMap.at(m_Registry.get<IDComponent>(src).ID);

            Entity srcEntity = {src, this};
            Entity destEntity = {dest, target.Raw()};
            DuplicateAnimationInstance(destEntity, srcEntity);
            //BuildBoneEntityIds(destEntity);  // Note (0x): rebuilding bone entity ids is unnecessary because the ids are the same in the target

            auto &anim = destEntity.GetComponent<AnimationComponent>();
            anim.RootBoneTransform = FindRootBoneTransform(destEntity, anim.BoneEntityIds);
        }
    }

    Ref<Scene> Scene::GetScene(const UUID &uuid)
    {
        if (s_ActiveScenes.contains(uuid))
            return s_ActiveScenes.at(uuid);

        return {};
    }

    Ref<PhysicsScene> Scene::GetPhysicsScene() const
    {
        if (!m_Registry.has<PhysicsSceneComponent>(m_SceneEntity))
            return nullptr;
        return m_Registry.get<PhysicsSceneComponent>(m_SceneEntity).PhysicsWorld;
    }

    void Scene::OnSceneTransition(const AssetHandle &scene)
    {
        if (m_OnSceneTransitionCallback)
            m_OnSceneTransitionCallback(scene);

        // Debug
        if (!m_OnSceneTransitionCallback)
        {
            AL_CORE_WARN("Cannot transition scene - no callback set!");
        }
    }


    // For copied AnimationComponent, need to create an independent AnimationGraph instance.
    void Scene::DuplicateAnimationInstance(Entity dest, Entity src)
    {
        AL_CORE_ASSERT(dest.HasComponent<AnimationComponent>(), "Destination entity does not have AnimationComponent!");
        auto &animDest = dest.GetComponent<AnimationComponent>();
        if (animDest.AnimationGraph)
        {
            if (auto animGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(animDest.AnimationGraphHandle);
                animGraphAsset)
            {
                animDest.AnimationGraph = animGraphAsset->CreateInstance();
            }

            auto &animSrc = src.GetComponent<AnimationComponent>();
            for (auto [id, srcValue] : animSrc.AnimationGraph->Ins)
            {
                try
                {
                    auto dstValue = animDest.AnimationGraph->InValue(id);
                    if (dstValue.isInt32())
                        dstValue.set(srcValue.getInt32());
                    else if (dstValue.isInt64())
                        dstValue.set(srcValue.getInt64());
                    else if (dstValue.isFloat32())
                        dstValue.set(srcValue.getFloat32());
                    else if (dstValue.isFloat64())
                        dstValue.set(srcValue.getFloat64());
                    else if (dstValue.isBool())
                        dstValue.set(srcValue.getBool());
                }
                catch (const std::out_of_range &)
                {
                }
            }
        }
    }


    Ref<Scene> Scene::CreateEmpty()
    {
        return Ref<Scene>::Create("Empty", false, false);
    }

    static void InsertMeshMaterials(const AssetHandle &meshSource, std::unordered_set<AssetHandle> &assetList)
    {
        if (auto meshSourceAsset = AssetManager::GetAsset<MeshSource>(meshSource); meshSourceAsset)
        {
            // Mesh materials
            const auto &materials = meshSourceAsset->GetMaterials();
            assetList.insert(materials.begin(), materials.end());

            for (AssetHandle handle : materials)
            {
                Ref<MaterialAsset> ma = AssetManager::GetAsset<MaterialAsset>(handle);
                std::array textures = {
                    ma->GetAlbedoMap(),
                    ma->GetNormalMap(),
                    ma->GetMetalnessMap(),
                    ma->GetRoughnessMap()
                };

                // Textures
                for (auto texture : textures)
                {
                    // ignore default 1x1 white texture (handle = 0)
                    if (texture && AssetManager::IsAssetHandleValid(texture->Handle))
                        assetList.insert(texture->Handle);
                }
            }
        }
    }

    std::pair<std::unordered_set<AssetHandle>, std::unordered_set<AssetHandle>> Scene::GetAssetList()
    {
        std::unordered_set<AssetHandle> assetList;
        std::unordered_set<AssetHandle> missingAssets;

        // MeshComponent
        {
            auto view = m_Registry.view<SubmeshComponent>();
            for (auto entity : view)
            {
                auto &mc = m_Registry.get<SubmeshComponent>(entity);
                if (mc.Mesh)
                {
                    if (AssetManager::GetMemoryAsset(mc.Mesh))
                        continue;

                    if (AssetManager::IsAssetHandleValid(mc.Mesh))
                    {
                        assetList.insert(mc.Mesh);

                        // MeshSource is required too

                        // Note (0x): it's dubious to continue if mesh asset cannot be retrieved.
                        //            the result will be that Hazelnut says its successfully built your asset pack,
                        //            and you'll be none the wiser as to why when you play the game you can't see some characters
                        Ref<Mesh> mesh = AssetManager::GetAsset<Mesh>(mc.Mesh);
                        if (!mesh)
                            continue;

                        auto meshSourceHandle = mesh->GetMeshSource();
                        if (auto meshSource = AssetManager::GetAsset<MeshSource>(meshSourceHandle); meshSource)
                        {
                            assetList.insert(meshSourceHandle);
                            InsertMeshMaterials(meshSourceHandle, assetList);
                        }
                        else
                        {
                            missingAssets.insert(meshSourceHandle);
                        }
                    }
                    else
                    {
                        missingAssets.insert(mc.Mesh);
                    }
                }

                if (mc.MaterialTable)
                {
                    auto &materialAssets = mc.MaterialTable->GetMaterials();
                    for (auto &[index, materialAssetHandle] : materialAssets)
                    {
                        if (AssetManager::IsAssetHandleValid(materialAssetHandle))
                        {
                            assetList.insert(materialAssetHandle);

                            Ref<MaterialAsset> materialAsset = AssetManager::GetAsset<MaterialAsset>(
                                materialAssetHandle);

                            std::array<Ref<Texture2D>, 4> textures = {
                                materialAsset->GetAlbedoMap(),
                                materialAsset->GetNormalMap(),
                                materialAsset->GetMetalnessMap(),
                                materialAsset->GetRoughnessMap()
                            };

                            // Textures
                            for (auto texture : textures)
                            {
                                if (texture && AssetManager::IsAssetHandleValid(texture->Handle))
                                    assetList.insert(texture->Handle);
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
                auto &mc = m_Registry.get<StaticMeshComponent>(entity);
                if (mc.StaticMesh)
                {
                    if (AssetManager::GetMemoryAsset(mc.StaticMesh))
                        continue;

                    if (AssetManager::IsAssetHandleValid(mc.StaticMesh))
                    {
                        assetList.insert(mc.StaticMesh);

                        // MeshSource is required too
                        Ref<StaticMesh> mesh = AssetManager::GetAsset<StaticMesh>(mc.StaticMesh);
                        
                        // Note (0x): it's dubious to continue if mesh asset cannot be retrieved.
                        //            the result will be that Hazelnut says its successfully built your asset pack,
                        //            and you'll be none the wiser as to why when you play the game you can't see some objects
                        if (!mesh)
                            continue;
                        auto meshSourceHandle = mesh->GetMeshSource();
                        if (auto meshSource = AssetManager::GetAsset<MeshSource>(meshSourceHandle); meshSource)
                        {
                            assetList.insert(meshSourceHandle);
                            InsertMeshMaterials(meshSourceHandle, assetList);
                        }
                        else
                        {
                            missingAssets.insert(meshSourceHandle);
                        }
                    }
                    else
                    {
                        missingAssets.insert(mc.StaticMesh);
                    }
                }

                if (mc.MaterialTable)
                {
                    auto &materialAssets = mc.MaterialTable->GetMaterials();
                    for (auto &[index, materialAssetHandle] : materialAssets)
                    {
                        if (AssetManager::IsAssetHandleValid(materialAssetHandle))
                        {
                            assetList.insert(materialAssetHandle);

                            Ref<MaterialAsset> materialAsset = AssetManager::GetAsset<MaterialAsset>(
                                materialAssetHandle);

                            std::array<Ref<Texture2D>, 4> textures = {
                                materialAsset->GetAlbedoMap(),
                                materialAsset->GetNormalMap(),
                                materialAsset->GetMetalnessMap(),
                                materialAsset->GetRoughnessMap()
                            };

                            // Textures
                            for (auto texture : textures)
                            {
                                if (texture && texture->Handle) // don't insert default white texture (handle = 0)
                                    assetList.insert(texture->Handle);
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
                const auto &ac = m_Registry.get<AnimationComponent>(entity);
                if (AssetManager::GetMemoryAsset(ac.AnimationGraphHandle))
                    continue;

                if (AssetManager::IsAssetHandleValid(ac.AnimationGraphHandle) && ac.AnimationGraph)
                {
                    if (auto animationGraph = AssetManager::GetAsset<AnimationGraphAsset>(ac.AnimationGraphHandle);
                        animationGraph)
                    {
                        assetList.insert(ac.AnimationGraphHandle);

                        auto skeletonHandle = animationGraph->GetSkeletonHandle();
                        if (auto skeletonAsset = AssetManager::GetAsset<SkeletonAsset>(skeletonHandle); skeletonAsset)
                        {
                            assetList.insert(skeletonAsset->Handle);
                            if (auto meshSource = AssetManager::GetAsset<MeshSource>(skeletonAsset->GetMeshSource());
                                meshSource && meshSource->HasSkeleton())
                            {
                                assetList.insert(meshSource->Handle);
                            }
                            else
                            {
                                missingAssets.insert(skeletonAsset->GetMeshSource());
                            }
                        }

                        const auto &animationHandles = animationGraph->GetAnimationHandles();
                        for (auto animationHandle : animationHandles)
                        {
                            if (auto animationAsset = AssetManager::GetAsset<AnimationAsset>(animationHandle);
                                animationAsset && animationAsset->GetAnimation())
                            {
                                assetList.insert(animationAsset->Handle);

                                // MeshSources are required also
                                for (auto meshSource : {animationAsset->GetAnimationSource(),
                                                        animationAsset->GetSkeletonSource()})
                                {
                                    if (meshSource && AssetManager::IsAssetHandleValid(meshSource))
                                    {
                                        assetList.insert(meshSource);
                                        // Don't need materials for skeleton or animations
                                        //InsertMeshMaterials(source, assetList);
                                    }
                                    else
                                    {
                                        missingAssets.insert(meshSource);
                                    }
                                }
                            }
                            else
                            {
                                missingAssets.insert(animationHandle);
                            }
                        }
                    }
                    else
                    {
                        missingAssets.insert(ac.AnimationGraphHandle);
                    }
                }
            }
        }

        // SpriteRendererComponent
        {
            auto view = m_Registry.view<SpriteRendererComponent>();
            for (auto entity : view)
            {
                const auto &src = m_Registry.get<SpriteRendererComponent>(entity);
                if (src.Texture)
                {
                    if (AssetManager::GetMemoryAsset(src.Texture))
                        continue;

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
                const auto &tc = m_Registry.get<TextComponent>(entity);
                if (tc.FontHandle)
                {
                    if (AssetManager::GetMemoryAsset(tc.FontHandle))
                        continue;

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
                const auto &bcc = m_Registry.get<BoxColliderComponent>(entity);
            }
        }

        // SphereColliderComponent
        {
            auto view = m_Registry.view<SphereColliderComponent>();
            for (auto entity : view)
            {
                const auto &scc = m_Registry.get<SphereColliderComponent>(entity);
            }
        }

        // CapsuleColliderComponent
        {
            auto view = m_Registry.view<CapsuleColliderComponent>();
            for (auto entity : view)
            {
                const auto &ccc = m_Registry.get<CapsuleColliderComponent>(entity);
            }
        }

        // MeshColliderComponent
        {
            auto view = m_Registry.view<MeshColliderComponent>();
            for (auto entity : view)
            {
                const auto &mcc = m_Registry.get<MeshColliderComponent>(entity);
                if (mcc.ColliderAsset)
                {
                    if (AssetManager::GetMemoryAsset(mcc.ColliderAsset))
                        continue;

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
                const auto &slc = m_Registry.get<SkyLightComponent>(entity);
                if (slc.SceneEnvironment)
                {
                    if (AssetManager::GetMemoryAsset(slc.SceneEnvironment))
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
        return { assetList, missingAssets };
    }
}
