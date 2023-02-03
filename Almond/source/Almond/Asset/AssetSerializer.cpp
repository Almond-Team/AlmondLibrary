#include "alpch.h"
#include "AssetSerializer.h"

#include "Almond/Utils/FileSystem.h"
#include "AssetManager.h"

#include "Almond/Renderer/Mesh.h"
#include "Almond/Renderer/Renderer.h"
#include "Almond/Renderer/MaterialAsset.h"
#include "Almond/Audio/AudioFileUtils.h"
#include "Almond/Audio/Sound.h"
#include "Almond/Scene/SceneSerializer.h"
#include "Almond/Asset/MeshColliderAsset.h"

#include "yaml-cpp/yaml.h"
#include "Almond/Utils/YAMLSerializationHelpers.h"
#include "Almond/Utils/SerializationMacros.h"

namespace Almond
{
	bool TextureSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		asset = Texture2D::Create(AssetManager::GetFileSystemPathString(metadata));
		asset->Handle = metadata.Handle;

		const bool result = asset.As<Texture2D>()->Loaded();

		if (!result)
		{
			asset->SetFlag(AssetFlag::Invalid, true);
		}

		return result;
	}

	bool FontSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		asset = Ref<Font>::Create(AssetManager::GetFileSystemPathString(metadata));
		asset->Handle = metadata.Handle;

#if 0
		// TODO(Yan): we should probably handle fonts not loading correctly
		bool result = asset.As<Font>()->Loaded();
		if (!result)
		{
			asset->SetFlag(AssetFlag::Invalid, true);
		}
#endif

		return true;
	}

	bool MeshAssetSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		asset = Ref<MeshSource>::Create(AssetManager::GetFileSystemPathString(metadata));
		asset->Handle = metadata.Handle;
		return !(asset.As<MeshSource>())->GetVertices().empty(); // Maybe?
	}

	void MaterialAssetSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
	{
		Ref<MaterialAsset> material = asset.As<MaterialAsset>();

		YAML::Emitter out;
		out << YAML::BeginMap; // Material
		out << YAML::Key << "Material" << YAML::Value;
		{
			out << YAML::BeginMap;

			// TODO(Yan): this should have shader UUID when that's a thing
			//            right now only supports PBR or Transparent shaders
<<<<<<< HEAD
			const Ref<Shader> transparentShader = Renderer::GetShaderLibrary()->Get("AlmondPBR_Transparent");
=======
			const Ref<Shader> transparentShader = Renderer::GetShaderLibrary()->Get("HazelPBR_Transparent");
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			const bool transparent = material->GetMaterial()->GetShader() == transparentShader;
			AL_SERIALIZE_PROPERTY(Transparent, transparent, out);

			AL_SERIALIZE_PROPERTY(AlbedoColor, material->GetAlbedoColor(), out);
			AL_SERIALIZE_PROPERTY(Emission, material->GetEmission(), out);
			if (!transparent)
			{
				AL_SERIALIZE_PROPERTY(UseNormalMap, material->IsUsingNormalMap(), out);
				AL_SERIALIZE_PROPERTY(Metalness, material->GetMetalness(), out);
				AL_SERIALIZE_PROPERTY(Roughness, material->GetRoughness(), out);
			}
			else
			{
				AL_SERIALIZE_PROPERTY(Transparency, material->GetTransparency(), out);
			}

			{
				Ref<Texture2D> albedoMap = material->GetAlbedoMap();
				const bool hasAlbedoMap = albedoMap ? !albedoMap.EqualsObject(Renderer::GetWhiteTexture()) : false;
				AssetHandle albedoMapHandle = hasAlbedoMap ? albedoMap->Handle : static_cast<AssetHandle>(0);
				AL_SERIALIZE_PROPERTY(AlbedoMap, albedoMapHandle, out);
			}
			if (!transparent)
			{
				{
					Ref<Texture2D> normalMap = material->GetNormalMap();
					const bool hasNormalMap = normalMap ? !normalMap.EqualsObject(Renderer::GetWhiteTexture()) : false;
					AssetHandle normalMapHandle = hasNormalMap ? normalMap->Handle : static_cast<AssetHandle>(0);
					AL_SERIALIZE_PROPERTY(NormalMap, normalMapHandle, out);
				}
				{
					Ref<Texture2D> metalnessMap = material->GetMetalnessMap();
					bool hasMetalnessMap = metalnessMap ? !metalnessMap.EqualsObject(Renderer::GetWhiteTexture()) : false;
					AssetHandle metalnessMapHandle = hasMetalnessMap ? metalnessMap->Handle : static_cast<AssetHandle>(0);
					AL_SERIALIZE_PROPERTY(MetalnessMap, metalnessMapHandle, out);
				}
				{
					Ref<Texture2D> roughnessMap = material->GetRoughnessMap();
					bool hasRoughnessMap = roughnessMap ? !roughnessMap.EqualsObject(Renderer::GetWhiteTexture()) : false;
					AssetHandle roughnessMapHandle = hasRoughnessMap ? roughnessMap->Handle : static_cast<AssetHandle>(0);
					AL_SERIALIZE_PROPERTY(RoughnessMap, roughnessMapHandle, out);
				}
			}

			AL_SERIALIZE_PROPERTY(MaterialFlags, material->GetMaterial()->GetFlags(), out);

			out << YAML::EndMap;
		}
		out << YAML::EndMap; // Material

		std::ofstream fout(AssetManager::GetFileSystemPath(metadata));
		fout << out.c_str();
	}

	bool MaterialAssetSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		std::ifstream stream(AssetManager::GetFileSystemPath(metadata));
		if (!stream.is_open()) return false;

		std::stringstream strStream;
		strStream << stream.rdbuf();

		YAML::Node root = YAML::Load(strStream.str());
		YAML::Node materialNode = root["Material"];

		bool transparent = false;
		AL_DESERIALIZE_PROPERTY(Transparent, transparent, materialNode, false);

		Ref<MaterialAsset> material = Ref<MaterialAsset>::Create(transparent);

		AL_DESERIALIZE_PROPERTY(AlbedoColor, material->GetAlbedoColor(), materialNode, glm::vec3(0.8f));
		AL_DESERIALIZE_PROPERTY(Emission, material->GetEmission(), materialNode, 0.0f);

		if (!transparent)
		{
			material->SetUseNormalMap(materialNode["UseNormalMap"] ? materialNode["UseNormalMap"].as<bool>() : false);
			AL_DESERIALIZE_PROPERTY(Metalness, material->GetMetalness(), materialNode, 0.0f);
			AL_DESERIALIZE_PROPERTY(Roughness, material->GetRoughness(), materialNode, 0.5f);
		}
		else
		{
			AL_DESERIALIZE_PROPERTY(Transparency, material->GetTransparency(), materialNode, 1.0f);
		}

		AssetHandle albedoMap, normalMap, metalnessMap, roughnessMap;
		AL_DESERIALIZE_PROPERTY(AlbedoMap, albedoMap, materialNode, (AssetHandle)0);
		if (!transparent)
		{
			AL_DESERIALIZE_PROPERTY(NormalMap, normalMap, materialNode, (AssetHandle)0);
			AL_DESERIALIZE_PROPERTY(MetalnessMap, metalnessMap, materialNode, (AssetHandle)0);
			AL_DESERIALIZE_PROPERTY(RoughnessMap, roughnessMap, materialNode, (AssetHandle)0);
		}
		if (albedoMap)
		{
			if (AssetManager::IsAssetHandleValid(albedoMap))
			{
				material->SetAlbedoMap(AssetManager::GetAsset<Texture2D>(albedoMap));
			}
		}
		if (normalMap)
		{
			if (AssetManager::IsAssetHandleValid(normalMap))
			{
				material->SetNormalMap(AssetManager::GetAsset<Texture2D>(normalMap));
			}
		}
		if (metalnessMap)
		{
			if (AssetManager::IsAssetHandleValid(metalnessMap))
			{
				material->SetMetalnessMap(AssetManager::GetAsset<Texture2D>(metalnessMap));
			}
		}
		if (roughnessMap)
		{
			if (AssetManager::IsAssetHandleValid(roughnessMap))
			{
				material->SetRoughnessMap(AssetManager::GetAsset<Texture2D>(roughnessMap));
			}
		}

		AL_DESERIALIZE_PROPERTY(MaterialFlags, roughnessMap, materialNode, (AssetHandle)0);
		if (materialNode["MaterialFlags"])
		{
			material->GetMaterial()->SetFlags(materialNode["MaterialFlags"].as<uint32_t>());
		}

		asset = material;
		asset->Handle = metadata.Handle;

		return true;
	}

	bool EnvironmentSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		auto [radiance, irradiance] = Renderer::CreateEnvironmentMap(AssetManager::GetFileSystemPathString(metadata));

		if (!radiance || !irradiance) return false;

		asset = Ref<Environment>::Create(radiance, irradiance);
		asset->Handle = metadata.Handle;

		return true;
	}

	void PhysicsMaterialSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
	{
		Ref<PhysicsMaterial> material = asset.As<PhysicsMaterial>();

		YAML::Emitter out;

		out << YAML::BeginMap;
		out << YAML::Key << "StaticFriction" << material->StaticFriction;
		out << YAML::Key << "DynamicFriction" << material->DynamicFriction;
		out << YAML::Key << "Bounciness" << material->Bounciness;
		out << YAML::EndMap;

		std::ofstream fout(AssetManager::GetFileSystemPath(metadata));
		fout << out.c_str();
	}

	bool PhysicsMaterialSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		const std::ifstream stream(AssetManager::GetFileSystemPath(metadata));
		if (!stream.is_open()) return false;

		std::stringstream strStream;
		strStream << stream.rdbuf();

		YAML::Node data = YAML::Load(strStream.str());

		float staticFriction = data["StaticFriction"] ? data["StaticFriction"].as<float>() : 0.6f;
		float dynamicFriction = data["DynamicFriction"] ? data["DynamicFriction"].as<float>() : 0.6f;
		float bounciness = data["Bounciness"] ? data["Bounciness"].as<float>() : 0.0f;

		asset = Ref<PhysicsMaterial>::Create(staticFriction, dynamicFriction, bounciness);
		asset->Handle = metadata.Handle;

		return true;
	}

	void AudioFileSourceSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
	{

	}

	bool AudioFileSourceSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		if (const auto opt = AudioFileUtils::GetFileInfo(metadata))
		{
			AudioFileUtils::AudioFileInfo info = opt.value();
			asset = Ref<AudioFile>::Create(info.Duration, info.SamplingRate, info.BitDepth, info.NumChannels, info.FileSize);
		}
		else
		{
			asset = Ref<AudioFile>::Create();
		}

		asset->Handle = metadata.Handle;

		return true;
	}

	void SoundConfigSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
	{
		Ref<SoundConfig> soundConfig = asset.As<SoundConfig>();

		YAML::Emitter out;

		out << YAML::BeginMap; // SoundConfig
		if (soundConfig->DataSourceAsset)
		{
			AL_SERIALIZE_PROPERTY(AssetID, soundConfig->DataSourceAsset, out);
		}

		AL_SERIALIZE_PROPERTY(IsLooping, (bool)soundConfig->bLooping, out);
		AL_SERIALIZE_PROPERTY(VolumeMultiplier, soundConfig->VolumeMultiplier, out);
		AL_SERIALIZE_PROPERTY(PitchMultiplier, soundConfig->PitchMultiplier, out);
		AL_SERIALIZE_PROPERTY(MasterReverbSend, soundConfig->MasterReverbSend, out);
		AL_SERIALIZE_PROPERTY(LPFilterValue, soundConfig->LPFilterValue, out);
		AL_SERIALIZE_PROPERTY(HPFilterValue, soundConfig->HPFilterValue, out);

		// TODO: move Spatialization to its own asset type
		out << YAML::Key << "Spatialization";
		out << YAML::BeginMap; // Spatialization

		auto& spatialConfig = soundConfig->Spatialization;
		AL_SERIALIZE_PROPERTY(Enabled, soundConfig->bSpatializationEnabled, out);
		AL_SERIALIZE_PROPERTY(AttenuationModel, static_cast<int>(spatialConfig->AttenuationMod), out);
		AL_SERIALIZE_PROPERTY(MinGain, spatialConfig->MinGain, out);
		AL_SERIALIZE_PROPERTY(MaxGain, spatialConfig->MaxGain, out);
		AL_SERIALIZE_PROPERTY(MinDistance, spatialConfig->MinDistance, out);
		AL_SERIALIZE_PROPERTY(MaxDistance, spatialConfig->MaxDistance, out);
		AL_SERIALIZE_PROPERTY(ConeInnerAngle, spatialConfig->ConeInnerAngleInRadians, out);
		AL_SERIALIZE_PROPERTY(ConeOuterAngle, spatialConfig->ConeOuterAngleInRadians, out);
		AL_SERIALIZE_PROPERTY(ConeOuterGain, spatialConfig->ConeOuterGain, out);
		AL_SERIALIZE_PROPERTY(DopplerFactor, spatialConfig->DopplerFactor, out);
		AL_SERIALIZE_PROPERTY(Rollor, spatialConfig->Rolloff, out);
		AL_SERIALIZE_PROPERTY(AirAbsorptionEnabled, spatialConfig->bAirAbsorptionEnabled, out);
		AL_SERIALIZE_PROPERTY(SpreadFromSourceSize, spatialConfig->bSpreadFromSourceSize, out);
		AL_SERIALIZE_PROPERTY(SourceSize, spatialConfig->SourceSize, out);
		AL_SERIALIZE_PROPERTY(Spread, spatialConfig->Spread, out);
		AL_SERIALIZE_PROPERTY(Focus, spatialConfig->Focus, out);

		out << YAML::EndMap; // Spatialization
		out << YAML::EndMap; // SoundConfig

		std::ofstream fout(AssetManager::GetFileSystemPath(metadata));
		fout << out.c_str();
	}

	bool SoundConfigSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		std::ifstream stream(AssetManager::GetFileSystemPath(metadata));
		if (!stream.is_open()) return false;


		std::stringstream strStream;
		strStream << stream.rdbuf();

		YAML::Node data = YAML::Load(strStream.str());

		auto soundConfig = Ref<SoundConfig>::Create();


		AssetHandle assetHandle = data["AssetID"] ? data["AssetID"].as<uint64_t>() : 0;

		if (AssetManager::IsAssetHandleValid(assetHandle))
		{
			soundConfig->DataSourceAsset = assetHandle;
		}
		else if (assetHandle != 0)
		{
			AL_CORE_ERROR("Tried to load invalid Audio File asset in SoundConfig: {0}", metadata.FilePath);
		}

		AL_DESERIALIZE_PROPERTY(IsLooping, soundConfig->bLooping, data, false);
		AL_DESERIALIZE_PROPERTY(VolumeMultiplier, soundConfig->VolumeMultiplier, data, 1.0f);
		AL_DESERIALIZE_PROPERTY(PitchMultiplier, soundConfig->PitchMultiplier, data, 1.0f);
		AL_DESERIALIZE_PROPERTY(MasterReverbSend, soundConfig->MasterReverbSend, data, 0.0f);
		AL_DESERIALIZE_PROPERTY(LPFilterValue, soundConfig->LPFilterValue, data, 20000.0f);
		AL_DESERIALIZE_PROPERTY(HPFilterValue, soundConfig->HPFilterValue, data, 0.0f);

		if (auto spConfigData = data["Spatialization"])
		{
			soundConfig->bSpatializationEnabled = spConfigData["Enabled"] ? spConfigData["Enabled"].as<bool>() : false;

			auto& spatialConfig = soundConfig->Spatialization;

			AL_DESERIALIZE_PROPERTY(Enabled, soundConfig->bSpatializationEnabled, spConfigData, false);
			spatialConfig->AttenuationMod = spConfigData["AttenuationModel"] ? static_cast<AttenuationModel>(spConfigData["AttenuationModel"].as<int>())
				: AttenuationModel::Inverse;

			AL_DESERIALIZE_PROPERTY(MinGain, spatialConfig->MinGain, spConfigData, 0.0f);
			AL_DESERIALIZE_PROPERTY(MaxGain, spatialConfig->MaxGain, spConfigData, 1.0f);
			AL_DESERIALIZE_PROPERTY(MinDistance, spatialConfig->MinDistance, spConfigData, 1.0f);
			AL_DESERIALIZE_PROPERTY(MaxDistance, spatialConfig->MaxDistance, spConfigData, 1000.0f);
			AL_DESERIALIZE_PROPERTY(ConeInnerAngle, spatialConfig->ConeInnerAngleInRadians, spConfigData, 6.283185f);
			AL_DESERIALIZE_PROPERTY(ConeOuterAngle, spatialConfig->ConeOuterAngleInRadians, spConfigData, 6.283185f);
			AL_DESERIALIZE_PROPERTY(ConeOuterGain, spatialConfig->ConeOuterGain, spConfigData, 0.0f);
			AL_DESERIALIZE_PROPERTY(DopplerFactor, spatialConfig->DopplerFactor, spConfigData, 1.0f);
			AL_DESERIALIZE_PROPERTY(Rollor, spatialConfig->Rolloff, spConfigData, 1.0f);
			AL_DESERIALIZE_PROPERTY(AirAbsorptionEnabled, spatialConfig->bAirAbsorptionEnabled, spConfigData, true);
			AL_DESERIALIZE_PROPERTY(SpreadFromSourceSize, spatialConfig->bSpreadFromSourceSize, spConfigData, true);
			AL_DESERIALIZE_PROPERTY(SourceSize, spatialConfig->SourceSize, spConfigData, 1.0f);
			AL_DESERIALIZE_PROPERTY(Spread, spatialConfig->Spread, spConfigData, 1.0f);
			AL_DESERIALIZE_PROPERTY(Focus, spatialConfig->Focus, spConfigData, 1.0f);
		}

		asset = soundConfig;
		asset->Handle = metadata.Handle;

		return true;
	}

	void SceneAssetSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
	{
		SceneSerializer serializer(asset.As<Scene>());
		serializer.Serialize(AssetManager::GetFileSystemPath(metadata).string());
	}

	bool SceneAssetSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		asset = Ref<Asset>::Create();
		asset->Handle = metadata.Handle;
		return true;
	}

	void MeshColliderSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
	{
		Ref<MeshColliderAsset> meshCollider = asset.As<MeshColliderAsset>();

		YAML::Emitter out;

		out << YAML::BeginMap;
		out << YAML::Key << "ColliderMesh" << YAML::Value << meshCollider->ColliderMesh;
		out << YAML::Key << "Material" << YAML::Value << meshCollider->Material;
		out << YAML::Key << "EnableVertexWelding" << YAML::Value << meshCollider->EnableVertexWelding;
		out << YAML::Key << "VertexWeldTolerance" << YAML::Value << meshCollider->VertexWeldTolerance;
		out << YAML::Key << "FlipNormals" << YAML::Value << meshCollider->FlipNormals;
		out << YAML::Key << "CheckZeroAreaTriangles" << YAML::Value << meshCollider->CheckZeroAreaTriangles;
		out << YAML::Key << "AreaTestEpsilon" << YAML::Value << meshCollider->AreaTestEpsilon;
		out << YAML::Key << "ShiftVerticesToOrigin" << YAML::Value << meshCollider->ShiftVerticesToOrigin;
		out << YAML::Key << "AlwaysShareShape" << YAML::Value << meshCollider->AlwaysShareShape;
		out << YAML::Key << "CollisionComplexity" << YAML::Value << static_cast<uint8_t>(meshCollider->CollisionComplexity);
		out << YAML::Key << "ColliderScale" << YAML::Value << meshCollider->ColliderScale;
		out << YAML::Key << "PreviewScale" << YAML::Value << meshCollider->PreviewScale;
		out << YAML::EndMap;

		std::ofstream fout(AssetManager::GetFileSystemPath(metadata));
		fout << out.c_str();
	}

	bool MeshColliderSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		const std::ifstream stream(AssetManager::GetFileSystemPath(metadata));
		if (!stream.is_open()) return false;

		std::stringstream strStream;
		strStream << stream.rdbuf();

		if (strStream.rdbuf()->in_avail() == 0) return false;

		YAML::Node data = YAML::Load(strStream.str());

		Ref<MeshColliderAsset> meshCollider = Ref<MeshColliderAsset>::Create();
		meshCollider->ColliderMesh = data["ColliderMesh"].as<AssetHandle>(0);
		meshCollider->Material = data["Material"].as<AssetHandle>(0);
		meshCollider->EnableVertexWelding = data["EnableVertexWelding"].as<bool>(true);
		meshCollider->VertexWeldTolerance = glm::clamp<float>(data["VertexWeldTolerance"].as<float>(0.1f), 0.05f, 1.0f);
		meshCollider->FlipNormals = data["FlipNormals"].as<bool>(false);
		meshCollider->CheckZeroAreaTriangles = data["CheckZeroAreaTriangles"].as<bool>(false);
		meshCollider->AreaTestEpsilon = glm::max(0.06f, data["AreaTestEpsilon"].as<float>(0.06f));
		meshCollider->ShiftVerticesToOrigin = data["ShiftVerticesToOrigin"].as<bool>(false);
		meshCollider->AlwaysShareShape = data["AlwaysShareShape"].as<bool>(false);
		meshCollider->CollisionComplexity = static_cast<ECollisionComplexity>(data["CollisionComplexity"].as<uint8_t>(0));
		meshCollider->ColliderScale = data["ColliderScale"].as<glm::vec3>(glm::vec3(1.0f));
		meshCollider->PreviewScale = data["PreviewScale"].as<glm::vec3>(glm::vec3(1.0f));

		asset = meshCollider;
		asset->Handle = metadata.Handle;
		return true;
	}
}
