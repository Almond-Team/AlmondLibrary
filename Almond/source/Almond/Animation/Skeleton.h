#pragma once

#include "Almond/Asset/Asset.h"
#include "Almond/Core/Base.h"

#include "Almond/Serialization/StreamWriter.h"
#include "Almond/Serialization/StreamReader.h"

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include <string>
#include <vector>

namespace Almond
{
	class MeshSource;

	// A skeleton is a hierarchy of bones.
	// Each bone has a transform that describes its position relative to its parent.
	// The bones arranged thus give the "rest pose" of the skeleton.
	class Skeleton
	{
	public:
		static constexpr uint32_t NullIndex = ~0;

	public:
		Skeleton() = default;
		Skeleton(uint32_t size);

		uint32_t AddBone(const std::string& name, uint32_t parentIndex, const glm::mat4& transform);
		[[nodiscard]] uint32_t GetBoneIndex(const std::string_view name) const;

		[[nodiscard]] uint32_t GetParentBoneIndex(const uint32_t boneIndex) const { AL_CORE_ASSERT(boneIndex < m_ParentBoneIndices.size(), "bone index out of range in Skeleton::GetParentIndex()!") return m_ParentBoneIndices[boneIndex]; }

		[[nodiscard]] uint32_t GetNumBones() const { return m_BoneNames.size(); }
		[[nodiscard]] const std::string& GetBoneName(const uint32_t boneIndex) const { AL_CORE_ASSERT(boneIndex < m_BoneNames.size(), "bone index out of range in Skeleton::GetBoneName()!") return m_BoneNames[boneIndex]; }
		[[nodiscard]] const auto& GetBoneNames() const { return m_BoneNames; }

		[[nodiscard]] std::vector<glm::vec3> GetBoneTranslations() const { return m_BoneTranslations; }
		[[nodiscard]] std::vector<glm::quat> GetBoneRotations() const { return m_BoneRotations; }
		[[nodiscard]] std::vector<glm::vec3> GetBoneScales() const { return m_BoneScales; }

		bool operator==(const Skeleton& other) const;

		bool operator!=(const Skeleton& other) const { return !(*this == other); }

		static void Serialize(StreamWriter* serializer, const Skeleton& instance)
		{
			serializer->WriteArray(instance.m_BoneNames);
			serializer->WriteArray(instance.m_ParentBoneIndices);

			serializer->WriteArray(instance.m_BoneTranslations);
			serializer->WriteArray(instance.m_BoneRotations);
			serializer->WriteArray(instance.m_BoneScales);
		}

		static void Deserialize(StreamReader* deserializer, Skeleton& instance)
		{
			deserializer->ReadArray(instance.m_BoneNames);
			deserializer->ReadArray(instance.m_ParentBoneIndices);

			deserializer->ReadArray(instance.m_BoneTranslations);
			deserializer->ReadArray(instance.m_BoneRotations);
			deserializer->ReadArray(instance.m_BoneScales);
		}
	private:
		std::vector<std::string> m_BoneNames;
		std::vector<uint32_t> m_ParentBoneIndices;
		
		// rest pose of skeleton. All in bone-local space (i.e. translation/rotation/scale relative to parent)
		std::vector<glm::vec3> m_BoneTranslations;
		std::vector<glm::quat> m_BoneRotations;
		std::vector<glm::vec3> m_BoneScales;
	};

	// Wraps a Skeleton as an "asset"
	// A skeleton ultimately comes from a mesh source (so named because it just so happened that meshes were
	// the first thing that "sources" were used for).   A source is an externally authored digital content file)
	class SkeletonAsset : public Asset
	{
	public:
		SkeletonAsset(const UUID& meshSource);
		SkeletonAsset(const Ref<MeshSource>& meshSource);

		static AssetType GetStaticType() { return AssetType::Skeleton; }
		virtual AssetType GetAssetType() const override { return GetStaticType(); }

		Ref<MeshSource> GetMeshSource() const;
		const Skeleton& GetSkeleton() const;

	private:
		Ref<MeshSource> m_MeshSource;
	};

}
