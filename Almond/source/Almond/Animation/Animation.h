#pragma once

#include "Almond/Asset/Asset.h"
#include "Almond/Core/Ref.h"

#include <glm/vec3.hpp>
#include <glm/gtc/quaternion.hpp>

#include <vector>

namespace Almond
{
    class MeshSource;

    namespace Utils::Animation {
        glm::vec3 SafeNormalize(const glm::vec3 v);
    }

    // Animation is a collection of keyed values for translation, rotation, and scale of a number of "tracks"
    // Typically one "track" = one bone of a skeleton.
    // (but later we may also want to animate other things, so a "track" isn't necessarily a bone)
    class Animation
    {
    public:
        Animation() = default;
        Animation(float duration, uint32_t numTracks, void *data);

        Animation(const Animation &) = delete;
        // copying animation is not allowed (because we don't want to copy the data)
        Animation &operator=(const Animation &) = delete;

        Animation(Animation &&other) noexcept;
        Animation &operator=(Animation &&other) noexcept;

        ~Animation();

        float GetDuration() const { return m_Duration; }
        uint32_t GetNumTracks() const { return m_NumTracks; }

        const void *GetData() const { return m_Data; }

        const glm::vec3 &GetRootTranslationEnd() const { return m_RootTranslationEnd; }
        const glm::quat &GetRootRotationEnd() const { return m_RootRotationEnd; }

    private:
        void *m_Data; // compressed track data. type erased so we do not leak acl headers into the engine
        glm::vec3 m_RootTranslationEnd;
        glm::quat m_RootRotationEnd;
        float m_Duration;
        uint32_t m_NumTracks;
    };


    // Animation asset.
    // Animations ultimately come from a mesh source (so named because it just so happened that meshes were
    // the first thing that "sources" were used for).   A source is an externally authored digital content file)
    // One AnimationAsset == one Animation
    // (so several AnimationAssets might all be referring to the same DCC file (different animations within that file)
    class AnimationAsset : public Asset
    {
    public:
        AnimationAsset(const AssetHandle &animationSource, const AssetHandle &skeletonSource, const std::string_view animationName,
                       bool extractRootMotion, uint32_t rootBoneIndex, const glm::vec3 &rootTranslationMask,
                       const glm::vec3 &rootRotationMask, bool bDiscardRootMotion);

        static AssetType GetStaticType() { return AssetType::Animation; }
        AssetType GetAssetType() const override { return GetStaticType(); }

        AssetHandle GetAnimationSource() const; // mesh source
        AssetHandle GetSkeletonSource() const;  // mesh source
        const std::string &GetAnimationName() const;

        // Parameters controlling extraction of root motion from the specified bone.
        bool IsExtractRootMotion() const; // true if we want to extract root motion from the specified bone
        uint32_t RootBoneIndex() const; // the index of the bone to extract root motion from
        const glm::bvec3& GetRootTranslationMask() const; // mask for translation, true = extract that component, false = do not
        const glm::bvec3& GetRootRotationMask() const; // mask for rotation, true = extract that component, false = do not
        
        // IsDiscardRootMotion() indicates what should happen with extracted root motion (if any).
        // True = discard extracted root motion. This converts an animation to "in place".
        // False = use extracted root motion will be used to create the animation's root motion track.
        // If IsExtractRootMotion() is false, then IsDiscardRootMotion() has no effect.
        bool IsDiscardRootMotion() const;

        // Note: can return nullptr (e.g. if dependent assets (e.g. the skeleton source, or the animation source) are deleted _after_ this AnimationAsset has been created.
        const Animation *GetAnimation() const;

        virtual void OnDependencyUpdated(AssetHandle handle) override;

    private:
        glm::bvec3 m_RootTranslationMask;
        glm::bvec3 m_RootRotationMask;
        AssetHandle m_AnimationSource;
        // Animation clips don't necessarily have to come from the same DCC file as the skeleton they are animating.
        AssetHandle m_SkeletonSource;
        // For example, the clips could be in one file, and the "skin" (with skeleton) in a separate file.
        std::string m_AnimationName;
        // The name of the animation within the DCC file (more robust against changes to the DCC than storing the index)
        uint32_t m_RootBoneIndex;
        bool m_IsExtractRootMotion;
        bool m_IsDiscardRootMotion;
    };


    // This kind of duplicates TransformComponent (see Components.h) and ideally we'd only have one or the other.Add commentMore actions
    // However, TransformComponent has a bit more baggage because it needs to support Euler angle rotations.
    // I don't want to drag that baggage around in the Animation code, hence this slightly smaller and simpler Transform struct.
    //
    // TODO: (0x): consider switching animation to use rtm::qvvf and remove this Transform struct
    struct Transform
    {
        glm::vec3 Translation = glm::zero<glm::vec3>();
        glm::quat Rotation = glm::identity<glm::quat>();
        glm::vec3 Scale = glm::one<glm::vec3>();

        static const Transform Identity;

        Transform Inverse() const
        {
            Transform result;
            result.Rotation = glm::inverse(Rotation);
            result.Scale = 1.0f / Scale;
            result.Translation = result.Rotation * (result.Scale * -Translation);
            return result;
        }

        Transform& operator*=(const Transform& rhs)
        {
            Translation += Rotation * (Scale * rhs.Translation);
            Rotation *= rhs.Rotation;
            Scale *= rhs.Scale;
            return *this;
        }
    };

    inline Transform operator*(const Transform& lhs, const Transform& rhs)
    {
        return
        {
            lhs.Translation + lhs.Rotation * (lhs.Scale * rhs.Translation),
            lhs.Rotation * rhs.Rotation,
            lhs.Scale * rhs.Scale
        };
    }


    struct Pose
    {
        Transform RootMotion;
        float AnimationDuration = 0.0f;
        float AnimationTimePos = 0.0f;
        uint32_t NumBones = 0;

        // HACK: Animation graph will allocate enough memory for NumBones bone transforms immediately after each instance of struct Pose.Add commentMore actions
        //       The following gives use access to the bone transforms.
        //
        // Why don't we put a std::vector<Transform> data member here instead?
        // Because we need struct Pose to be compatible with choc::value::Value, which does not support dynamically
        // sized types like std::vector (and we can't use a statically sized std::array<Transform, NumBones> because we
        // don't know NumBones at compile time).
        const Transform* GetBoneTransforms() const { return reinterpret_cast<const Transform*>(this + 1); }
        Transform* GetBoneTransforms() { return reinterpret_cast<Transform*>(this + 1); }
    };
}
