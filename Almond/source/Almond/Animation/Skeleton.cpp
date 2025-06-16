#include "alpch.h"
#include "Skeleton.h"

#include "Almond/Asset/AssetManager.h"
#include "Almond/Math/Math.h"
#include "Almond/Renderer/Mesh.h"

namespace Almond
{
    Skeleton::Skeleton(uint32_t size)
    {
        m_BoneNames.reserve(size);
        m_ParentBoneIndices.reserve(size);
        m_BoneTranslations.reserve(size);
        m_BoneRotations.reserve(size);
        m_BoneScales.reserve(size);
        m_BoneLengths.reserve(size);
    }


    uint32_t Skeleton::AddBone(const std::string &name, uint32_t parentIndex, const glm::mat4 &transform)
    {
        uint32_t index = static_cast<uint32_t>(m_BoneNames.size());
        m_BoneNames.emplace_back(name);
        m_ParentBoneIndices.emplace_back(parentIndex);
        m_BoneTranslations.emplace_back();
        m_BoneRotations.emplace_back();
        m_BoneScales.emplace_back();
        Math::DecomposeTransform(transform, m_BoneTranslations.back(), m_BoneRotations.back(), m_BoneScales.back());

        return index;
    }


    uint32_t Skeleton::GetBoneIndex(const std::string_view name) const
    {
        for (size_t i = 0; i < m_BoneNames.size(); ++i)
        {
            if (m_BoneNames[i] == name)
            {
                return static_cast<uint32_t>(i);
            }
        }
        return NullIndex;
    }

    std::vector<uint32_t> Skeleton::GetChildBoneIndexes(const uint32_t boneIndex) const
    {
        std::vector<uint32_t> childBoneIndexes;
        for (size_t i = 0; i < m_ParentBoneIndices.size(); ++i)
        {
            if (m_ParentBoneIndices[i] == boneIndex)
            {
                childBoneIndexes.emplace_back(static_cast<uint32_t>(i));
            }
        }
        return childBoneIndexes;
    }

    glm::mat4 Skeleton::GetRestPoseTransform(const uint32_t boneIndex) const
    {
        AL_CORE_ASSERT(boneIndex < m_BoneNames.size(), "bone index out of range in Skeleton::GetRestPoseTransform()!");
        return Math::ComposeTransform(m_BoneTranslations[boneIndex], m_BoneRotations[boneIndex],
                                      m_BoneScales[boneIndex]);
    }

    void Skeleton::SetBones(std::vector<std::string> boneNames, std::vector<uint32_t> parentBoneIndices,
                            std::vector<glm::vec3> boneTranslations, std::vector<glm::quat> boneRotations,
                            std::vector<glm::vec3> boneScales)
    {
        AL_CORE_ASSERT(parentBoneIndices.size() == boneNames.size());
        AL_CORE_ASSERT(boneTranslations.size() == boneNames.size());
        AL_CORE_ASSERT(boneRotations.size() == boneNames.size());
        AL_CORE_ASSERT(boneScales.size() == boneNames.size());
        m_BoneNames = std::move(boneNames);
        m_ParentBoneIndices = std::move(parentBoneIndices);
        m_BoneTranslations = std::move(boneTranslations);
        m_BoneRotations = std::move(boneRotations);
        m_BoneScales = std::move(boneScales);

        DeriveBoneLengths();
    }

    void Skeleton::DeriveBoneLengths()
    {
        uint32_t N = GetNumBones();
        std::vector<glm::mat4> modelSpaceTransforms(N);
        modelSpaceTransforms[0] = GetRestPoseTransform(0);
        for (uint32_t i = 1; i < N; ++i)
        {
            modelSpaceTransforms[i] = modelSpaceTransforms[GetParentBoneIndex(i)] * GetRestPoseTransform(i);
        }

        m_BoneLengths.resize(N);
        for (uint32_t i = 0; i < N; i++)
        {
            auto boneTransform = modelSpaceTransforms[i];
            auto children = GetChildBoneIndexes(i);

            float length = 0.25f;
            if (children.empty())
            {
                // set leaf bone length to 1/2 scale of parent, if any
                if (auto parent = GetParentBoneIndex(i); parent != Skeleton::NullIndex)
                {
                    length = GetBoneLength(parent) * 0.5f;
                }
            }
            else
            {
                const glm::mat4 &firstChildBoneTransform = modelSpaceTransforms[children[0]];
                glm::vec3 direction = firstChildBoneTransform[3] - boneTransform[3];
                length = glm::length(direction);
            }

            m_BoneLengths[i] = length;
        }
    }


    SkeletonAsset::SkeletonAsset(const AssetHandle &meshSource) :
        m_MeshSource(meshSource)
    {
    }


    AssetHandle SkeletonAsset::GetMeshSource() const
    {
        return m_MeshSource;
    }

    void SkeletonAsset::OnDependencyUpdated(AssetHandle)
    {
        Library::GetAssetManager()->ReloadDataAsync(Handle);
    }

    const Skeleton &SkeletonAsset::GetSkeleton() const
    {
        Ref<MeshSource> meshSource = AssetManager::GetAsset<MeshSource>(m_MeshSource);
        AL_CORE_ASSERT(meshSource && meshSource->HasSkeleton());
        return *meshSource->GetSkeleton();
    }
}
