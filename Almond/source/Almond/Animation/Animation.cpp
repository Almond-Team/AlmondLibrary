#include "alpch.h"
#include "Animation.h"

#include "Almond/Asset/AssetManager.h"
#include "Almond/Renderer/Mesh.h"

#include <acl/core/ansi_allocator.h>
#include <acl/compression/compress.h>
#include <acl/decompression/decompress.h>

#include <glm/gtc/type_ptr.hpp>

namespace Almond
{
    namespace Utils::Animation
    {

        glm::vec3 SafeNormalize(const glm::vec3 v)
        {
            float length2 = glm::length2(v);
            if (length2 > glm::epsilon<float>())
            {
                return glm::normalize(v);
            }
            return glm::zero<glm::vec3>();
        }

        acl::iallocator &GetAnimationAllocator()
        {
            static acl::ansi_allocator s_Allocator;
            return s_Allocator;
        }


        struct RootBoneTrackWriter : acl::track_writer
        {
            RootBoneTrackWriter(glm::vec3 &translation, glm::quat &rotation) :
                m_Rotation(rotation)
                , m_Translation(translation)
            {
            }

            static constexpr bool skip_all_scales() { return true; }

            static constexpr bool skip_track_rotation(uint32_t track_index) { return track_index > 0; }
            static constexpr bool skip_track_translation(uint32_t track_index) { return track_index > 0; }
            static constexpr bool skip_track_scale(uint32_t track_index) { return true; }

            void RTM_SIMD_CALL write_rotation(uint32_t /*track_index*/, rtm::quatf_arg0 rotation) const
            {
                rtm::quat_store(rotation, value_ptr(m_Rotation));
            }

            void RTM_SIMD_CALL write_translation(uint32_t /*track_index*/, rtm::vector4f_arg0 translation) const
            {
                rtm::vector_store3(translation, value_ptr(m_Translation));
            }

        private:
            glm::quat &m_Rotation;
            glm::vec3 &m_Translation;
        };
    }

    const Transform Transform::Identity = {};

    Animation::Animation(const float duration, const uint32_t numTracks, void *data) :
        m_Data(data)
        , m_RootTranslationEnd(0.0f, 0.0f, 0.0f)
        , m_RootRotationEnd(1.0f, 0.0f, 0.0f, 0.0f)
        , m_Duration(duration)
        , m_NumTracks(numTracks)
    {
        Utils::Animation::RootBoneTrackWriter writeEnd(m_RootTranslationEnd, m_RootRotationEnd);
        acl::decompression_context<acl::default_transform_decompression_settings> context;
        context.initialize(*static_cast<acl::compressed_tracks *>(data));
        context.seek(m_Duration, acl::sample_rounding_policy::none);
        context.decompress_track(0, writeEnd);
    }


    Animation::Animation(Animation &&other) noexcept :
        m_Data(other.m_Data)
        , m_RootTranslationEnd(other.m_RootTranslationEnd)
        , m_RootRotationEnd(other.m_RootRotationEnd)
        , m_Duration(other.m_Duration)
        , m_NumTracks(other.m_NumTracks)
    {
        other.m_Data = nullptr; // we've moved the data, so make sure it doesn't get deleted
    }


    Animation &Animation::operator=(Animation &&other) noexcept
    {
        if (this != &other)
        {
            m_Data = other.m_Data;
            m_Duration = other.m_Duration;
            m_NumTracks = other.m_NumTracks;
            m_RootTranslationEnd = other.m_RootTranslationEnd;
            m_RootRotationEnd = other.m_RootRotationEnd;
            other.m_Data = nullptr; // we've moved the data, so make sure it doesn't get deleted
        }
        return *this;
    }


    Animation::~Animation()
    {
        if (m_Data)
        {
            acl::iallocator &allocator = Utils::Animation::GetAnimationAllocator();
            allocator.deallocate(m_Data, static_cast<acl::compressed_tracks *>(m_Data)->get_size());
        }
    }


    AnimationAsset::AnimationAsset(const AssetHandle &animationSource, const AssetHandle &skeletonSource,
                                   const std::string_view animationName, bool extractRootMotion, uint32_t rootBoneIndex,
                                   const glm::vec3 &rootTranslationMask, const glm::vec3 &rootRotationMask,
                                   bool discardRootMotion) :
        m_RootTranslationMask(rootTranslationMask)
        , m_RootRotationMask(rootRotationMask)
        , m_AnimationSource(animationSource)
        , m_SkeletonSource(skeletonSource)
        , m_AnimationName(animationName)
        , m_RootBoneIndex(rootBoneIndex)
        , m_IsExtractRootMotion(extractRootMotion)
        , m_IsDiscardRootMotion(discardRootMotion)
    {
        AL_CORE_ASSERT(rootTranslationMask.x == 0.0f || rootTranslationMask.x == 1.0f);
        AL_CORE_ASSERT(rootTranslationMask.y == 0.0f || rootTranslationMask.y == 1.0f);
        AL_CORE_ASSERT(rootTranslationMask.z == 0.0f || rootTranslationMask.z == 1.0f);
        AL_CORE_ASSERT(rootRotationMask.x == 0.0f || rootRotationMask.x == 1.0f);
        AL_CORE_ASSERT(rootRotationMask.y == 0.0f || rootRotationMask.y == 1.0f);
        AL_CORE_ASSERT(rootRotationMask.z == 0.0f || rootRotationMask.z == 1.0f);
    }

    void AnimationAsset::OnDependencyUpdated(AssetHandle handle)
    {
        Library::GetAssetManager()->ReloadDataAsync(handle);
    }

    AssetHandle AnimationAsset::GetAnimationSource() const
    {
        return m_AnimationSource;
    }


    AssetHandle AnimationAsset::GetSkeletonSource() const
    {
        return m_SkeletonSource;
    }


    const std::string &AnimationAsset::GetAnimationName() const
    {
        return m_AnimationName;
    }


    bool AnimationAsset::IsExtractRootMotion() const
    {
        return m_IsExtractRootMotion;
    }

    uint32_t AnimationAsset::RootBoneIndex() const
    {
        return m_RootBoneIndex;
    }

    const glm::bvec3 &AnimationAsset::GetRootTranslationMask() const
    {
        return m_RootTranslationMask;
    }


    const glm::bvec3 &AnimationAsset::GetRootRotationMask() const
    {
        return m_RootRotationMask;
    }

    bool AnimationAsset::IsDiscardRootMotion() const
    {
        return m_IsDiscardRootMotion;
    }

    const Animation *AnimationAsset::GetAnimation() const
    {
        Ref<MeshSource> animationSource = AssetManager::GetAsset<MeshSource>(m_AnimationSource);
        Ref<MeshSource> skeletonSource = AssetManager::GetAsset<MeshSource>(m_SkeletonSource);
        if (animationSource && skeletonSource && skeletonSource->GetSkeleton())
        {
            return animationSource->GetAnimation(m_AnimationName, *skeletonSource->GetSkeleton(), m_IsExtractRootMotion,
                                                 m_RootBoneIndex, m_RootTranslationMask, m_RootRotationMask,
                                                 m_IsDiscardRootMotion);
        }
        return nullptr;
    }
}
