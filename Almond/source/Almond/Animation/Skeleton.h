#pragma once

#include "Almond/Asset/Asset.h"

#include <glm/ext/matrix_float4x4.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace Almond
{
    class MeshSource;

    // A skeleton is a hierarchy of bones (technically they're actually "joints",
    // but the term "bone" is widely used for these, so that's what I've gone with).
    // Each bone has a transform that describes its position relative to its parent.
    // The bones arranged thus give the "rest pose" of the skeleton.
    class Skeleton
    {
    public:
        static constexpr uint32_t NullIndex = ~0;

        Skeleton() = default;
        Skeleton(uint32_t size);

        bool IsEmpty() const { return m_BoneNames.empty(); }

        uint32_t AddBone(const std::string &name, uint32_t parentIndex, const glm::mat4 &transform);
        uint32_t GetBoneIndex(std::string_view name) const;

        uint32_t GetParentBoneIndex(const uint32_t boneIndex) const
        {
            AL_CORE_ASSERT(boneIndex < m_ParentBoneIndices.size(),
                           "bone index out of range in Skeleton::GetParentIndex()!");
            return m_ParentBoneIndices[boneIndex];
        }

        std::vector<uint32_t> GetChildBoneIndexes(const uint32_t boneIndex) const;

        const auto &GetParentBoneIndices() const { return m_ParentBoneIndices; }

        uint32_t GetNumBones() const { return static_cast<uint32_t>(m_BoneNames.size()); }

        const std::string &GetBoneName(const uint32_t boneIndex) const
        {
            AL_CORE_ASSERT(boneIndex < m_BoneNames.size(), "bone index out of range in Skeleton::GetBoneName()!");
            return m_BoneNames[boneIndex];
        }

        const auto &GetBoneNames() const { return m_BoneNames; }

        const auto &GetBoneTranslations() const { return m_BoneTranslations; }
        const auto &GetBoneRotations() const { return m_BoneRotations; }
        const auto &GetBoneScales() const { return m_BoneScales; }

        float GetBoneLength(const uint32_t boneIndex) const
        {
            AL_CORE_ASSERT(boneIndex < m_BoneLengths.size(), "bone index out of range in Skeleton::GetBoneLength()!");
            return m_BoneLengths[boneIndex];
        }

        // returns transform for [boneIndex]th bone at rest pose
        // transform is in bone-space (i.e. relative to parent)
        glm::mat4 GetRestPoseTransform(const uint32_t boneIndex) const;

        void SetBones(std::vector<std::string> boneNames, std::vector<uint32_t> parentBoneIndices,
                      std::vector<glm::vec3> boneTranslations, std::vector<glm::quat> boneRotations,
                      std::vector<glm::vec3> boneScales);

        // Work out the distance from each bone (joint) to the next bone (joint) in the hierarchy.
        // Leaf bones (joints) are problematic since the raw assets generally don't directly have this length.
        // For now, they are just set to 1/2 length of parent.
        // (Other more complicated methods are possible, but involve coupling the skeleton to a skin)
        void DeriveBoneLengths();

    private:
        std::vector<std::string> m_BoneNames;
        std::vector<uint32_t> m_ParentBoneIndices;

        // rest pose of skeleton. All in bone-local space (i.e. translation/rotation/scale relative to parent)
        std::vector<glm::vec3> m_BoneTranslations;
        std::vector<glm::quat> m_BoneRotations;
        std::vector<glm::vec3> m_BoneScales;

        std::vector<float> m_BoneLengths;
    };

    // Wraps a Skeleton as an "asset"
    // A skeleton ultimately comes from a mesh source (so named because it just so happened that meshes were
    // the first thing that "sources" were used for).   A source is an externally authored digital content file)
    class SkeletonAsset : public Asset
    {
    public:
        SkeletonAsset(const AssetHandle &meshSource);

        static AssetType GetStaticType() { return AssetType::Skeleton; }
        AssetType GetAssetType() const override { return GetStaticType(); }

        AssetHandle GetMeshSource() const;
        const Skeleton &GetSkeleton() const;

        void OnDependencyUpdated(AssetHandle handle) override;

    private:
        AssetHandle m_MeshSource;
    };
}
