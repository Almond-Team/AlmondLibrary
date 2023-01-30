#include "alpch.h"
#include "SceneSerializer.h"

#include "Entity.h"
#include "Components.h"
#include "Almond/Physics/3D/CookingFactory.h"
#include "Almond/Physics/3D/PhysicsSystem.h"
#include "Almond/Audio/AudioComponent.h"
#include "Almond/Audio/AudioEngine.h"

#include "Almond/Asset/AssetManager.h"

#include "yaml-cpp/yaml.h"

#include "Almond/Utils/YAMLSerializationHelpers.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <fstream>
#include <filesystem>
#include <ranges>

namespace Almond {

	SceneSerializer::SceneSerializer(const Ref<Scene>& scene)
		: m_Scene(scene)
	{
	}

	void SceneSerializer::SerializeEntity(YAML::Emitter& out, Entity entity)
	{
		UUID uuid = entity.GetComponent<IDComponent>().ID;
		out << YAML::BeginMap; // Entity
		out << YAML::Key << "Entity";
		out << YAML::Value << uuid;

		if (entity.HasComponent<TagComponent>())
		{
			out << YAML::Key << "TagComponent";
			out << YAML::BeginMap; // TagComponent

			const auto& tag = entity.GetComponent<TagComponent>().Tag;
			out << YAML::Key << "Tag" << YAML::Value << tag;

			out << YAML::EndMap; // TagComponent
		}

		if (entity.HasComponent<RelationshipComponent>())
		{
			auto& relationshipComponent = entity.GetComponent<RelationshipComponent>();
			out << YAML::Key << "Parent" << YAML::Value << relationshipComponent.ParentHandle;

			out << YAML::Key << "Children";
			out << YAML::Value << YAML::BeginSeq;

			for (auto child : relationshipComponent.Children)
			{
				out << YAML::BeginMap;
				out << YAML::Key << "Handle" << YAML::Value << child;
				out << YAML::EndMap;
			}
			out << YAML::EndSeq;
		}
		
		if (entity.HasComponent<TransformComponent>())
		{
			out << YAML::Key << "TransformComponent";
			out << YAML::BeginMap; // TransformComponent

			const auto& transform = entity.GetComponent<TransformComponent>();
			out << YAML::Key << "Position" << YAML::Value << transform.Translation;
			out << YAML::Key << "Rotation" << YAML::Value << transform.Rotation;
			out << YAML::Key << "Scale" << YAML::Value << transform.Scale;

			out << YAML::EndMap; // TransformComponent
		}

		if (entity.HasComponent<MeshComponent>())
		{
			out << YAML::Key << "MeshComponent";
			out << YAML::BeginMap; // MeshComponent

			MeshComponent& mc = entity.GetComponent<MeshComponent>();
			out << YAML::Key << "AssetID" << YAML::Value << mc.Mesh;
			out << YAML::Key << "SubmeshIndex" << YAML::Value << mc.SubmeshIndex;

			auto materialTable = mc.MaterialTable;
			if (materialTable->GetMaterialCount() > 0)
			{
				out << YAML::Key << "MaterialTable" << YAML::Value << YAML::BeginMap; // MaterialTable

				for (uint32_t i = 0; i < materialTable->GetMaterialCount(); i++)
				{
					AssetHandle handle = (materialTable->HasMaterial(i) ? materialTable->GetMaterial(i)->Handle : static_cast<AssetHandle>(0));
					out << YAML::Key << i << YAML::Value << handle;

				}

				out << YAML::EndMap; // MaterialTable
			}

			out << YAML::EndMap; // MeshComponent
		}

		if (entity.HasComponent<StaticMeshComponent>())
		{
			out << YAML::Key << "StaticMeshComponent";
			out << YAML::BeginMap; // StaticMeshComponent

			StaticMeshComponent& smc = entity.GetComponent<StaticMeshComponent>();
			out << YAML::Key << "AssetID" << YAML::Value << smc.StaticMesh;

			auto materialTable = smc.MaterialTable;
			if (materialTable->GetMaterialCount() > 0)
			{
				out << YAML::Key << "MaterialTable" << YAML::Value << YAML::BeginMap; // MaterialTable

				for (uint32_t i = 0; i < materialTable->GetMaterialCount(); i++)
				{
					AssetHandle handle = (materialTable->HasMaterial(i) ? materialTable->GetMaterial(i)->Handle : static_cast<AssetHandle>(0));
					out << YAML::Key << i << YAML::Value << handle;

				}

				out << YAML::EndMap; // MaterialTable
			}

			out << YAML::EndMap; // StaticMeshComponent
		}

		if (entity.HasComponent<DirectionalLightComponent>())
		{
			out << YAML::Key << "DirectionalLightComponent";
			out << YAML::BeginMap; // DirectionalLightComponent

			auto& [Radiance, Intensity, CastShadows, SoftShadows, LightSize, ShadowAmount] = entity.GetComponent<DirectionalLightComponent>();
			out << YAML::Key << "Intensity" << YAML::Value << Intensity;
			out << YAML::Key << "Radiance" << YAML::Value << Radiance;
			out << YAML::Key << "CastShadows" << YAML::Value << CastShadows;
			out << YAML::Key << "SoftShadows" << YAML::Value << SoftShadows;
			out << YAML::Key << "LightSize" << YAML::Value << LightSize;
			out << YAML::Key << "ShadowAmount" << YAML::Value << ShadowAmount;

			out << YAML::EndMap; // DirectionalLightComponent
		}

		if (entity.HasComponent<PointLightComponent>())
		{
			out << YAML::Key << "PointLightComponent";
			out << YAML::BeginMap; // PointLightComponent

			const auto& lightComponent = entity.GetComponent<PointLightComponent>();
			out << YAML::Key << "Radiance" << YAML::Value << lightComponent.Radiance;
			out << YAML::Key << "Intensity" << YAML::Value << lightComponent.Intensity;
			out << YAML::Key << "CastShadows" << YAML::Value << lightComponent.CastsShadows;
			out << YAML::Key << "SoftShadows" << YAML::Value << lightComponent.SoftShadows;
			out << YAML::Key << "MinRadius" << YAML::Value << lightComponent.MinRadius;
			out << YAML::Key << "Radius" << YAML::Value << lightComponent.Radius;
			out << YAML::Key << "LightSize" << YAML::Value << lightComponent.LightSize;
			out << YAML::Key << "Falloff" << YAML::Value << lightComponent.Falloff;

			out << YAML::EndMap; // PointLightComponent
		}

		if (entity.HasComponent<SkyLightComponent>())
		{
			out << YAML::Key << "SkyLightComponent";
			out << YAML::BeginMap; // SkyLightComponent

			auto& skyLightComponent = entity.GetComponent<SkyLightComponent>();
			out << YAML::Key << "EnvironmentMap" << YAML::Value << (AssetManager::IsMemoryAsset(skyLightComponent.SceneEnvironment) ? static_cast<AssetHandle>(0) : skyLightComponent.SceneEnvironment);
			out << YAML::Key << "Intensity" << YAML::Value << skyLightComponent.Intensity;
			out << YAML::Key << "Lod" << YAML::Value << skyLightComponent.Lod;
			out << YAML::Key << "DynamicSky" << YAML::Value << skyLightComponent.DynamicSky;
			if (skyLightComponent.DynamicSky)
			{
				out << YAML::Key << "TurbidityAzimuthInclination" << YAML::Value << skyLightComponent.TurbidityAzimuthInclination;
			}

			out << YAML::EndMap; // SkyLightComponent
		}

		if (entity.HasComponent<SpriteRendererComponent>())
		{
			out << YAML::Key << "SpriteRendererComponent";
			out << YAML::BeginMap; // SpriteRendererComponent

			auto& spriteRendererComponent = entity.GetComponent<SpriteRendererComponent>();
			out << YAML::Key << "Color" << YAML::Value << spriteRendererComponent.Color;
			if (spriteRendererComponent.Texture)
			{
				out << YAML::Key << "TextureAssetPath" << YAML::Value << "path/to/asset";
			}
			out << YAML::Key << "TilingFactor" << YAML::Value << spriteRendererComponent.TilingFactor;

			out << YAML::EndMap; // SpriteRendererComponent
		}

		if (entity.HasComponent<TextComponent>())
		{
			out << YAML::Key << "TextComponent";
			out << YAML::BeginMap; // TextComponent

			auto& textComponent = entity.GetComponent<TextComponent>();
			out << YAML::Key << "TextString" << YAML::Value << textComponent.TextString;
			out << YAML::Key << "FontHandle" << YAML::Value << textComponent.FontHandle;
			out << YAML::Key << "Color" << YAML::Value << textComponent.Color;
			out << YAML::Key << "LineSpacing" << YAML::Value << textComponent.LineSpacing;
			out << YAML::Key << "Kerning" << YAML::Value << textComponent.Kerning;
			out << YAML::Key << "MaxWidth" << YAML::Value << textComponent.MaxWidth;

			out << YAML::EndMap; // TextComponent
		}
		
		if (entity.HasComponent<RigidBodyComponent>())
		{
			out << YAML::Key << "RigidBodyComponent";
			out << YAML::BeginMap; // RigidBodyComponent

			auto& rigidbodyComponent = entity.GetComponent<RigidBodyComponent>();
			out << YAML::Key << "BodyType" << YAML::Value << static_cast<int>(rigidbodyComponent.BodyType);
			out << YAML::Key << "LayerID" << YAML::Value << rigidbodyComponent.LayerID;
			out << YAML::Key << "Mass" << YAML::Value << rigidbodyComponent.Mass;
			out << YAML::Key << "LinearDrag" << YAML::Value << rigidbodyComponent.LinearDrag;
			out << YAML::Key << "AngularDrag" << YAML::Value << rigidbodyComponent.AngularDrag;
			out << YAML::Key << "DisableGravity" << YAML::Value << rigidbodyComponent.DisableGravity;
			out << YAML::Key << "IsKinematic" << YAML::Value << rigidbodyComponent.IsKinematic;
			//out << YAML::Key << "Layer" << YAML::Value << rigidbodyComponent.Layer;
			out << YAML::Key << "CollisionDetection" << YAML::Value << static_cast<uint32_t>(rigidbodyComponent.CollisionDetection);
			out << YAML::Key << "LockFlags" << YAML::Value << rigidbodyComponent.LockFlags;

			out << YAML::EndMap; // RigidBodyComponent
		}

		if (entity.HasComponent<FixedJointComponent>())
		{
			out << YAML::Key << "FixedJointComponent";
			out << YAML::BeginMap; // FixedJointComponent

			auto& [ConnectedEntity, IsBreakable, BreakForce, BreakTorque, EnableCollision, EnablePreProcessing] = entity.GetComponent<FixedJointComponent>();
			out << YAML::Key << "ConnectedEntity" << YAML::Value << ConnectedEntity;
			out << YAML::Key << "IsBreakable" << YAML::Value << IsBreakable;
			out << YAML::Key << "BreakForce" << YAML::Value << BreakForce;
			out << YAML::Key << "BreakTorque" << YAML::Value << BreakTorque;
			out << YAML::Key << "EnableCollision" << YAML::Value << EnableCollision;
			out << YAML::Key << "EnablePreProcessing" << YAML::Value << EnablePreProcessing;


			out << YAML::EndMap; // FixedJointComponent
		}

		if (entity.HasComponent<BoxColliderComponent>())
		{
			out << YAML::Key << "BoxColliderComponent";
			out << YAML::BeginMap; // BoxColliderComponent

			auto& boxColliderComponent = entity.GetComponent<BoxColliderComponent>();
			out << YAML::Key << "Offset" << YAML::Value << boxColliderComponent.Offset;
			out << YAML::Key << "HalfSize" << YAML::Value << boxColliderComponent.HalfSize;
			out << YAML::Key << "IsTrigger" << YAML::Value << boxColliderComponent.IsTrigger;

			if (boxColliderComponent.Material)
			{
				out << YAML::Key << "Material" << YAML::Value << boxColliderComponent.Material;
			}
			else
			{
				out << YAML::Key << "Material" << YAML::Value << 0;
			}

			out << YAML::EndMap; // BoxColliderComponent
		}

		if (entity.HasComponent<SphereColliderComponent>())
		{
			out << YAML::Key << "SphereColliderComponent";
			out << YAML::BeginMap; // SphereColliderComponent

			auto& sphereColliderComponent = entity.GetComponent<SphereColliderComponent>();
			out << YAML::Key << "Radius" << YAML::Value << sphereColliderComponent.Radius;
			out << YAML::Key << "IsTrigger" << YAML::Value << sphereColliderComponent.IsTrigger;
			out << YAML::Key << "Offset" << YAML::Value << sphereColliderComponent.Offset;

			if (sphereColliderComponent.Material)
			{
				out << YAML::Key << "Material" << YAML::Value << sphereColliderComponent.Material;
			}
			else
			{
				out << YAML::Key << "Material" << YAML::Value << 0;
			}

			out << YAML::EndMap; // SphereColliderComponent
		}

		if (entity.HasComponent<CapsuleColliderComponent>())
		{
			out << YAML::Key << "CapsuleColliderComponent";
			out << YAML::BeginMap; // CapsuleColliderComponent

			auto& capsuleColliderComponent = entity.GetComponent<CapsuleColliderComponent>();
			out << YAML::Key << "Radius" << YAML::Value << capsuleColliderComponent.Radius;
			out << YAML::Key << "Height" << YAML::Value << capsuleColliderComponent.Height;
			out << YAML::Key << "Offset" << YAML::Value << capsuleColliderComponent.Offset;
			out << YAML::Key << "IsTrigger" << YAML::Value << capsuleColliderComponent.IsTrigger;

			if (capsuleColliderComponent.Material)
			{
				out << YAML::Key << "Material" << YAML::Value << capsuleColliderComponent.Material;
			}
			else
			{
				out << YAML::Key << "Material" << YAML::Value << 0;
			}

			out << YAML::EndMap; // CapsuleColliderComponent
		}

		if (entity.HasComponent<MeshColliderComponent>())
		{
			out << YAML::Key << "MeshColliderComponent";
			out << YAML::BeginMap; // MeshColliderComponent

			auto& meshColliderComponent = entity.GetComponent<MeshColliderComponent>();

			out << YAML::Key << "ColliderHandle" << YAML::Value << meshColliderComponent.ColliderAsset;
			out << YAML::Key << "IsTrigger" << YAML::Value << meshColliderComponent.IsTrigger;
			out << YAML::Key << "UseSharedShape" << YAML::Value << meshColliderComponent.UseSharedShape;
			out << YAML::Key << "OverrideMaterial" << YAML::Value << meshColliderComponent.OverrideMaterial;
			out << YAML::Key << "CollisionComplexity" << YAML::Value << static_cast<uint8_t>(meshColliderComponent.CollisionComplexity);
			out << YAML::EndMap; // MeshColliderComponent
		}

		if (entity.HasComponent<AudioComponent>())
		{
#define AL_SERIALIZE_PROPERTY(propName, propVal, outputData) outputData << YAML::Key << #propName << YAML::Value << propVal

			out << YAML::Key << "AudioComponent";
			out << YAML::BeginMap; // AudioComponent
			const auto& audioComponent = entity.GetComponent<AudioComponent>();

			AL_SERIALIZE_PROPERTY(StartEvent,			 audioComponent.StartEvent,				out);
			AL_SERIALIZE_PROPERTY(StartCommandID,		 audioComponent.StartCommandID,			out);

			AL_SERIALIZE_PROPERTY(PlayOnAwake,			 audioComponent.bPlayOnAwake,			out);
			AL_SERIALIZE_PROPERTY(StopIfEntityDestroyed, audioComponent.bStopIfEntityDestroyed, out);
			AL_SERIALIZE_PROPERTY(VolumeMultiplier,		 audioComponent.VolumeMultiplier,		out);
			AL_SERIALIZE_PROPERTY(PitchMultiplier,		 audioComponent.PitchMultiplier,		out);
			AL_SERIALIZE_PROPERTY(AutoDestroy,			 audioComponent.bAutoDestroy,			out);

			out << YAML::EndMap; // AudioComponent
		}

		if (entity.HasComponent<AudioListenerComponent>())
		{
			out << YAML::Key << "AudioListenerComponent";
			out << YAML::BeginMap; // AudioComponent
			const auto& audioListenerComponent = entity.GetComponent<AudioListenerComponent>();
			AL_SERIALIZE_PROPERTY(Active,				audioListenerComponent.Active,					out);
			AL_SERIALIZE_PROPERTY(ConeInnerAngle,		audioListenerComponent.ConeInnerAngleInRadians, out);
			AL_SERIALIZE_PROPERTY(ConeOuterAngle,		audioListenerComponent.ConeOuterAngleInRadians, out);
			AL_SERIALIZE_PROPERTY(ConeOuterGain,		audioListenerComponent.ConeOuterGain,			out);
			out << YAML::EndMap; // AudioComponent

#undef AL_SERIALIZE_PROPERTY
		}

		out << YAML::EndMap; // Entity
	}

	void SceneSerializer::Serialize(const std::filesystem::path& filepath)
	{
		YAML::Emitter out;
		out << YAML::BeginMap;
		out << YAML::Key << "Scene";
		out << YAML::Value << m_Scene->GetName();

		out << YAML::Key << "Entities";
		out << YAML::Value << YAML::BeginSeq;

		// Sort entities by UUID (for better serializing)
		std::map<UUID, entt::entity> sortedEntityMap;
		const auto idComponentView = m_Scene->m_Registry.view<IDComponent>();
		for (const auto entity : idComponentView)
		{
			sortedEntityMap[idComponentView.get<IDComponent>(entity).ID] = entity;
		}

		// Serialize sorted entities
		for (auto entity : sortedEntityMap | std::views::values)
		{
			SerializeEntity(out, { entity, m_Scene.Raw() });
		}

		out << YAML::EndSeq;
		
		// Scene Audio
		MiniAudioEngine::Get().SerializeSceneAudio(out, m_Scene);

		out << YAML::EndMap;

		std::ofstream fout(filepath);
		fout << out.c_str();
	}

	void SceneSerializer::SerializeRuntime(const std::filesystem::path& filepath)
	{
		// Not implemented
		AL_CORE_ASSERT(false);
	}

	void SceneSerializer::DeserializeEntities(YAML::Node& entitiesNode, Ref<Scene> scene)
	{
		for (auto entity : entitiesNode)
		{
			uint64_t uuid = entity["Entity"].as<uint64_t>();

			std::string name;
			if (auto tagComponent = entity["TagComponent"])
			{
				name = tagComponent["Tag"].as<std::string>();
			}

			//HZ_CORE_INFO("Deserialized Entity '{0}' with ID '{1}'", name, uuid);

			Entity deserializedEntity = scene->CreateEntityWithID(uuid, name);

			auto& relationshipComponent = deserializedEntity.GetComponent<RelationshipComponent>();
			uint64_t parentHandle = entity["Parent"] ? entity["Parent"].as<uint64_t>() : 0;
			relationshipComponent.ParentHandle = parentHandle;

			if (auto children = entity["Children"])
			{
				for (auto child : children)
				{
					uint64_t childHandle = child["Handle"].as<uint64_t>();
					relationshipComponent.Children.push_back(childHandle);
				}
			}

			if (auto transformComponent = entity["TransformComponent"])
			{
				// Entities always have transforms
				auto& transform = deserializedEntity.GetComponent<TransformComponent>();
				transform.Translation = transformComponent["Position"].as<glm::vec3>();
				YAML::Node rotationNode = transformComponent["Rotation"];
				// Rotations used to be stored as quaternions
				if (rotationNode.size() == 4)
				{
					glm::quat rotation = transformComponent["Rotation"].as<glm::quat>();
					transform.Rotation = glm::eulerAngles(rotation);
				}
				else
				{
					AL_CORE_ASSERT(rotationNode.size() == 3);
					transform.Rotation = transformComponent["Rotation"].as<glm::vec3>();
				}
				transform.Scale = transformComponent["Scale"].as<glm::vec3>();
			}

			if (auto meshComponent = entity["MeshComponent"])
			{
				auto& component = deserializedEntity.AddComponent<MeshComponent>();

				AssetHandle assetHandle = meshComponent["AssetID"].as<uint64_t>();
				if (AssetManager::IsAssetHandleValid(assetHandle))
				{
					const AssetMetadata& metadata = AssetManager::GetMetadata(assetHandle);
					if (metadata.Type == AssetType::Mesh)
					{
						component.Mesh = assetHandle;
					}
					else if (metadata.Type == AssetType::MeshSource)
					{
						// Create new mesh
						Ref<MeshSource> meshAsset = AssetManager::GetAsset<MeshSource>(assetHandle);
						std::filesystem::path meshPath = metadata.FilePath;
						std::filesystem::path meshDirectory = Library::GetMeshPath();
						std::string filename = fmt::format("{0}.almesh", meshPath.stem().string());
						Ref<Mesh> mesh = AssetManager::CreateNewAsset<Mesh>(filename, meshDirectory.string(), meshAsset);
						component.Mesh = mesh->Handle;
						AssetImporter::Serialize(mesh);
					}
				}
				/*else
				{
					component.Mesh = Ref<Asset>::Create().As<Mesh>();
					component.Mesh->SetFlag(AssetFlag::Missing, true);

					std::string filepath = meshComponent["AssetPath"] ? meshComponent["AssetPath"].as<std::string>() : "";
					if (filepath.empty())
					{
						HZ_CORE_ERROR("Tried to load non-existent mesh in Entity: {0}", deserializedEntity.GetUUID());
					}
					else
					{
						HZ_CORE_ERROR("Tried to load invalid mesh '{0}' in Entity {1}", filepath, deserializedEntity.GetUUID());
						component.Mesh->SetFlag(AssetFlag::Invalid, true);
					}
				}*/

				if (meshComponent["SubmeshIndex"])
				{
					component.SubmeshIndex = meshComponent["SubmeshIndex"].as<uint32_t>();
				}

				if (meshComponent["MaterialTable"])
				{
					YAML::Node materialTableNode = meshComponent["MaterialTable"];
					for (auto materialEntry : materialTableNode)
					{
						uint32_t index = materialEntry.first.as<uint32_t>();
						auto materialAsset = materialEntry.second.as<AssetHandle>();
						if (materialAsset && AssetManager::IsAssetHandleValid(materialAsset))
						{
							component.MaterialTable->SetMaterial(index, AssetManager::GetAsset<MaterialAsset>(materialAsset));
						}
					}
				}
			}

			if (auto staticMeshComponent = entity["StaticMeshComponent"])
			{
				auto& component = deserializedEntity.AddComponent<StaticMeshComponent>();

				AssetHandle assetHandle = staticMeshComponent["AssetID"].as<uint64_t>();
				if (AssetManager::IsAssetHandleValid(assetHandle))
				{
					const AssetMetadata& metadata = AssetManager::GetMetadata(assetHandle);
					component.StaticMesh = assetHandle;
				}

				if (staticMeshComponent["MaterialTable"])
				{
					YAML::Node materialTableNode = staticMeshComponent["MaterialTable"];
					for (auto materialEntry : materialTableNode)
					{
						uint32_t index = materialEntry.first.as<uint32_t>();
						auto materialAsset = materialEntry.second.as<AssetHandle>();
						if (materialAsset && AssetManager::IsAssetHandleValid(materialAsset))
						{
							component.MaterialTable->SetMaterial(index, AssetManager::GetAsset<MaterialAsset>(materialAsset));
						}
					}
				}
			}
			
			if (auto directionalLightComponent = entity["DirectionalLightComponent"]; directionalLightComponent)
			{
				auto& component = deserializedEntity.AddComponent<DirectionalLightComponent>();
				component.Intensity = directionalLightComponent["Intensity"].as<float>(1.0f);
				component.Radiance = directionalLightComponent["Radiance"].as<glm::vec3>(glm::vec3(1.0f));
				component.CastShadows = directionalLightComponent["CastShadows"].as<bool>(true);
				component.SoftShadows = directionalLightComponent["SoftShadows"].as<bool>(true);
				component.LightSize = directionalLightComponent["LightSize"].as<float>(0.5f);
				component.ShadowAmount = directionalLightComponent["ShadowAmount"].as<float>(1.0f);
			}

			if (auto pointLightComponent = entity["PointLightComponent"]; pointLightComponent)
			{
				auto& component = deserializedEntity.AddComponent<PointLightComponent>();
				component.Radiance = pointLightComponent["Radiance"].as<glm::vec3>();
				component.Intensity = pointLightComponent["Intensity"].as<float>();
				component.CastsShadows = pointLightComponent["CastShadows"].as<bool>();
				component.SoftShadows = pointLightComponent["SoftShadows"].as<bool>();
				component.LightSize = pointLightComponent["LightSize"].as<float>();
				component.Radius = pointLightComponent["Radius"].as<float>();
				component.MinRadius = pointLightComponent["MinRadius"].as<float>();
				component.Falloff = pointLightComponent["Falloff"].as<float>();
			}

			if (auto skyLightComponent = entity["SkyLightComponent"])
			{
				auto& component = deserializedEntity.AddComponent<SkyLightComponent>();

				if (skyLightComponent["EnvironmentMap"])
				{
					AssetHandle assetHandle = skyLightComponent["EnvironmentMap"].as<uint64_t>();
					if (AssetManager::IsAssetHandleValid(assetHandle))
					{
						component.SceneEnvironment = assetHandle;
					}
				}

				component.Intensity = skyLightComponent["Intensity"].as<float>();
				component.Lod = skyLightComponent["Lod"].as<float>(1.0f); // default matches original SkyLightComponent.Lod default

				if (skyLightComponent["DynamicSky"])
				{
					component.DynamicSky = skyLightComponent["DynamicSky"].as<bool>();
					if (component.DynamicSky)
					{
						component.TurbidityAzimuthInclination = skyLightComponent["TurbidityAzimuthInclination"].as<glm::vec3>();
						//skyLightComponent.SceneEnvironment = AssetManager::CreateMemoryOnlyAsset<Environment>(preethamEnv, preethamEnv);
					}
				}

				//if (!AssetManager::IsAssetHandleValid(component.SceneEnvironment))
				//{
				//	HZ_CORE_ERROR("Tried to load invalid environment map in Entity {0}", deserializedEntity.GetUUID());
				//}
			}

			if (auto spriteRendererComponent = entity["SpriteRendererComponent"])
			{
				auto& component = deserializedEntity.AddComponent<SpriteRendererComponent>();
				component.Color = spriteRendererComponent["Color"].as<glm::vec4>();
				component.TilingFactor = spriteRendererComponent["TilingFactor"].as<float>();
			}

			if (auto textComponent = entity["TextComponent"])
			{
				auto& component = deserializedEntity.AddComponent<TextComponent>();
				component.TextString = textComponent["TextString"].as<std::string>();
				component.TextHash = std::hash<std::string>()(component.TextString);
				AssetHandle fontHandle = textComponent["FontHandle"].as<uint64_t>();
				if (AssetManager::IsAssetHandleValid(fontHandle))
				{
					component.FontHandle = fontHandle;
				}
				else
				{
					component.FontHandle = Font::GetDefaultFont()->Handle;
				}
				component.Color = textComponent["Color"].as<glm::vec4>();
				component.LineSpacing = textComponent["LineSpacing"].as<float>();
				component.Kerning = textComponent["Kerning"].as<float>();
				component.MaxWidth = textComponent["MaxWidth"].as<float>();
			}

			if (auto rigidBodyComponent = entity["RigidBodyComponent"])
			{
				if (rigidBodyComponent["BodyType"] && static_cast<RigidBodyComponent::Type>(rigidBodyComponent["BodyType"].as<int>()) == RigidBodyComponent::Type::Dynamic)
				{
					auto& component = deserializedEntity.AddComponent<RigidBodyComponent>();
					component.BodyType = static_cast<RigidBodyComponent::Type>(rigidBodyComponent["BodyType"].as<int>(0));
					component.Mass = rigidBodyComponent["Mass"].as<float>(1.0f);
					component.LinearDrag = rigidBodyComponent["LinearDrag"].as<float>(0.0f);
					component.AngularDrag = rigidBodyComponent["AngularDrag"].as<float>(0.05f);
					component.DisableGravity = rigidBodyComponent["DisableGravity"].as<bool>(false);
					component.IsKinematic = rigidBodyComponent["IsKinematic"].as<bool>(false);
					component.LayerID = rigidBodyComponent["Layer"].as<uint32_t>(0);

					component.CollisionDetection = static_cast<CollisionDetectionType>(rigidBodyComponent["CollisionDetection"].as<uint32_t>(0));

					if (auto lockFlagsNode = rigidBodyComponent["LockFlags"])
					{
						component.LockFlags = lockFlagsNode.as<uint8_t>(0);
					}
					else
					{
						component.LockFlags |= rigidBodyComponent["Constraints"]["LockPositionX"].as<bool>(false) ? static_cast<uint8_t>(ActorLockFlag::TranslationX) : 0;
						component.LockFlags |= rigidBodyComponent["Constraints"]["LockPositionY"].as<bool>(false) ? static_cast<uint8_t>(ActorLockFlag::TranslationY) : 0;
						component.LockFlags |= rigidBodyComponent["Constraints"]["LockPositionZ"].as<bool>(false) ? static_cast<uint8_t>(ActorLockFlag::TranslationZ) : 0;
						component.LockFlags |= rigidBodyComponent["Constraints"]["LockRotationX"].as<bool>(false) ? static_cast<uint8_t>(ActorLockFlag::RotationX) : 0;
						component.LockFlags |= rigidBodyComponent["Constraints"]["LockRotationY"].as<bool>(false) ? static_cast<uint8_t>(ActorLockFlag::RotationY) : 0;
						component.LockFlags |= rigidBodyComponent["Constraints"]["LockRotationZ"].as<bool>(false) ? static_cast<uint8_t>(ActorLockFlag::RotationZ) : 0;
					}
				}
			}

			if (auto fixedJointComponent = entity["FixedJointComponent"])
			{
				auto& component = deserializedEntity.AddComponent<FixedJointComponent>();
				component.ConnectedEntity = fixedJointComponent["ConnectedEntity"].as<UUID>(0);
				component.IsBreakable = fixedJointComponent["IsBreakable"].as<bool>(true);
				component.BreakForce = fixedJointComponent["BreakForce"].as<float>(100.0f);
				component.BreakTorque = fixedJointComponent["BreakTorque"].as<float>(10.0f);
				component.EnableCollision = fixedJointComponent["EnableCollision"].as<bool>(false);
				component.EnablePreProcessing = fixedJointComponent["EnablePreProcessing"].as<bool>(true);
			}

			if (auto boxColliderComponent = entity["BoxColliderComponent"])
			{
				auto& component = deserializedEntity.AddComponent<BoxColliderComponent>();
				component.Offset = boxColliderComponent["Offset"].as<glm::vec3>();
				if (boxColliderComponent["Size"])
				{
					component.HalfSize = boxColliderComponent["Size"].as<glm::vec3>() / 2.0f;
				}
				else
				{
					component.HalfSize = boxColliderComponent["HalfSize"].as<glm::vec3>(glm::vec3(0.5f));
				}
				component.IsTrigger = boxColliderComponent["IsTrigger"] ? boxColliderComponent["IsTrigger"].as<bool>() : false;

				auto material = boxColliderComponent["Material"];
				if (material && AssetManager::IsAssetHandleValid(material.as<uint64_t>()))
				{
					component.Material = material.as<uint64_t>();
				}
			}

			if (auto sphereColliderComponent = entity["SphereColliderComponent"])
			{
				auto& component = deserializedEntity.AddComponent<SphereColliderComponent>();
				component.Radius = sphereColliderComponent["Radius"].as<float>();
				component.IsTrigger = sphereColliderComponent["IsTrigger"] ? sphereColliderComponent["IsTrigger"].as<bool>() : false;
				component.Offset = sphereColliderComponent["Offset"].as<glm::vec3>(glm::vec3(0.0f));

				auto material = sphereColliderComponent["Material"];
				if (material && AssetManager::IsAssetHandleValid(material.as<uint64_t>()))
					component.Material = material.as<uint64_t>();
			}

			if (auto capsuleColliderComponent = entity["CapsuleColliderComponent"])
			{
				auto& component = deserializedEntity.AddComponent<CapsuleColliderComponent>();
				component.Radius = capsuleColliderComponent["Radius"].as<float>();
				component.Height = capsuleColliderComponent["Height"].as<float>();
				component.Offset = capsuleColliderComponent["Offset"].as<glm::vec3>(glm::vec3{ 0.0f, 0.0f, 0.0f });

				component.IsTrigger = capsuleColliderComponent["IsTrigger"] ? capsuleColliderComponent["IsTrigger"].as<bool>() : false;

				auto material = capsuleColliderComponent["Material"];
				if (material && AssetManager::IsAssetHandleValid(material.as<uint64_t>()))
				{
					component.Material = material.as<uint64_t>();
				}
			}

			if (auto meshColliderComponent = entity["MeshColliderComponent"])
			{
				auto& component = deserializedEntity.AddComponent<MeshColliderComponent>();

				if (meshColliderComponent["ColliderHandle"])
				{
					component.ColliderAsset = meshColliderComponent["ColliderHandle"].as<AssetHandle>(0);
					component.UseSharedShape = meshColliderComponent["UseSharedShape"].as<bool>(false);
					component.OverrideMaterial = meshColliderComponent["OverrideMaterial"].as<AssetHandle>(0);
					component.CollisionComplexity = static_cast<ECollisionComplexity>(meshColliderComponent["CollisionComplexity"].as<uint8_t>(0));

					if (deserializedEntity.HasComponent<MeshComponent>())
					{
						const auto& mc = deserializedEntity.GetComponent<MeshComponent>();
						component.SubmeshIndex = mc.SubmeshIndex;
					}

					Ref<MeshColliderAsset> colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(component.ColliderAsset);

					// Most likely a memory only asset from a previous session, re-create the asset
					if (!colliderAsset)
					{
						if (deserializedEntity.HasComponent<MeshComponent>())
						{
							const auto& mc = deserializedEntity.GetComponent<MeshComponent>();
							component.ColliderAsset = AssetManager::CreateMemoryOnlyAsset<MeshColliderAsset>(mc.Mesh);
						}
						else if (deserializedEntity.HasComponent<StaticMeshComponent>())
						{
							component.ColliderAsset = AssetManager::CreateMemoryOnlyAsset<MeshColliderAsset>(deserializedEntity.GetComponent<StaticMeshComponent>().StaticMesh);
						}

						colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(component.ColliderAsset);
						colliderAsset->CollisionComplexity = component.CollisionComplexity;
					}

					if (colliderAsset && !PhysicsSystem::GetMeshCache().Exists(colliderAsset))
					{
						CookingFactory::CookMesh(colliderAsset);
					}
				}
				else
				{
					AssetHandle colliderMesh = 0;

					if (deserializedEntity.HasComponent<MeshComponent>())
					{
						colliderMesh = deserializedEntity.GetComponent<MeshComponent>().Mesh;
					}
					else if (deserializedEntity.HasComponent<StaticMeshComponent>())
					{
						colliderMesh = deserializedEntity.GetComponent<StaticMeshComponent>().StaticMesh;
					}

					if (bool overrideMesh = meshColliderComponent["OverrideMesh"].as<bool>(false))
					{
						AssetHandle tempHandle = meshColliderComponent["AssetID"].as<uint64_t>(0);
						overrideMesh = AssetManager::IsAssetHandleValid(tempHandle);
						colliderMesh = overrideMesh ? tempHandle : colliderMesh;
					}

					component.ColliderAsset = AssetManager::CreateMemoryOnlyAsset<MeshColliderAsset>(colliderMesh);

					if (AssetManager::IsAssetHandleValid(component.ColliderAsset))
					{
						CookingFactory::CookMesh(component.ColliderAsset);
					}
					else
					{
						AL_CORE_WARN("MeshColliderComponent in use without valid mesh!");
					}

					auto material = meshColliderComponent["Material"];
					if (material && AssetManager::IsAssetHandleValid(material.as<AssetHandle>(0)))
					{
						component.OverrideMaterial = material.as<AssetHandle>();
					}
				}

				component.IsTrigger = meshColliderComponent["IsTrigger"].as<bool>(false);
			}

			// NOTE(Peter): This can probably be removed eventually
			if (auto physicsLayerComponent = entity["PhysicsLayerComponent"])
			{
				if (!deserializedEntity.HasComponent<RigidBodyComponent>() && deserializedEntity.HasAny<BoxColliderComponent, SphereColliderComponent, CapsuleColliderComponent, MeshColliderComponent>())
				{
					deserializedEntity.AddComponent<RigidBodyComponent>();
				}

				if (deserializedEntity.HasComponent<RigidBodyComponent>())
				{
					deserializedEntity.GetComponent<RigidBodyComponent>().LayerID = physicsLayerComponent["LayerID"].as<uint32_t>(0);
				}
			}

			if (auto audioComponent = entity["AudioComponent"])
			{
#define AL_DESERIALIZE_PROPERTY(propName, destination, inputData, defaultValue) destination = inputData[#propName] ? inputData[#propName].as<decltype(defaultValue)>() : defaultValue

				auto& component = deserializedEntity.AddComponent<AudioComponent>();

				AL_DESERIALIZE_PROPERTY(StartEvent, component.StartEvent, audioComponent, std::string(""));
				component.StartCommandID = audioComponent["StartCommandID"] ? Audio::CommandID::FromUnsignedInt(audioComponent["StartCommandID"].as<uint32_t>()) : Audio::CommandID::InvalidID();

				AL_DESERIALIZE_PROPERTY(PlayOnAwake, component.bPlayOnAwake, audioComponent, false);
				AL_DESERIALIZE_PROPERTY(StopIfEntityDestroyed, component.bStopIfEntityDestroyed, audioComponent, true);
				AL_DESERIALIZE_PROPERTY(VolumeMultiplier, component.VolumeMultiplier, audioComponent, 1.0f);
				AL_DESERIALIZE_PROPERTY(PitchMultiplier, component.PitchMultiplier, audioComponent, 1.0f);
				AL_DESERIALIZE_PROPERTY(AutoDestroy, component.bAutoDestroy, audioComponent, false);
			}

			if (auto audioListener = entity["AudioListenerComponent"])
			{
				auto& component = deserializedEntity.AddComponent<AudioListenerComponent>();
				component.Active = audioListener["Active"] ? audioListener["Active"].as<bool>() : false;
				component.ConeInnerAngleInRadians = audioListener["ConeInnerAngle"] ? audioListener["ConeInnerAngle"].as<float>() : 6.283185f;
				component.ConeOuterAngleInRadians = audioListener["ConeOuterAngle"] ? audioListener["ConeOuterAngle"].as<float>() : 6.283185f;
				component.ConeOuterGain = audioListener["ConeOuterGain"] ? audioListener["ConeOuterGain"].as<float>() : 1.0f;
#undef AL_DESERIALIZE_PROPERTY
			}
		}
	}

	bool SceneSerializer::Deserialize(const std::filesystem::path& filepath)
	{
		std::ifstream stream(filepath);
		AL_CORE_ASSERT(stream);
		std::stringstream strStream;
		strStream << stream.rdbuf();

		YAML::Node data = YAML::Load(strStream.str());
		if (!data["Scene"]) return false;

		std::string sceneName = data["Scene"].as<std::string>();
		AL_CORE_INFO("Deserializing scene '{0}'", sceneName);

		if (sceneName == "UntitledScene")
		{
			std::filesystem::path path = filepath;
			sceneName = path.stem().string();
		}

		m_Scene->SetName(sceneName);

		if (auto entities = data["Entities"])
		{
			DeserializeEntities(entities, m_Scene);
		}

		if(auto sceneAudio = data["SceneAudio"])
		{
			MiniAudioEngine::Get().DeserializeSceneAudio(sceneAudio);
		}

		// Sort IdComponent by by entity handle (which is essentially the order in which they were created)
		// This ensures a consistent ordering when iterating IdComponent (for example: when rendering scene hierarchy panel)
		m_Scene->m_Registry.sort<IDComponent>([this](const auto lhs, const auto rhs)
		{
			auto lhsEntity = m_Scene->m_EntityIDMap.find(lhs.ID);
			auto rhsEntity = m_Scene->m_EntityIDMap.find(rhs.ID);
			return static_cast<uint32_t>(lhsEntity->second) < static_cast<uint32_t>(rhsEntity->second);
		});

		return true;
	}

	bool SceneSerializer::DeserializeRuntime(const std::filesystem::path& filepath)
	{
		// Not implemented
		AL_CORE_ASSERT(false);
		return false;
	}
}
