#pragma once
#include "Almond/Animation/Animation.h"
#include "Almond/Animation/AnimationGraph.h"
#include "Almond/Animation/NodeDescriptor.h"
#include "Almond/Animation/PoseTrackWriter.h"

#include <acl/decompression/decompress.h>
#include <CDT/CDT.h>
#include <glm/glm.hpp>

#define DECLARE_ID(name) static constexpr Identifier name{ #name }

namespace Almond::AnimationGraph
{
    struct Prototype;

    struct BlendSpaceVertex : NodeProcessor
    {
        BlendSpaceVertex(const char *dbgName, const UUID &id, uint32_t poseSize);

        virtual void Init(const Skeleton *) override;
        void EnsureAnimation();
        void UpdateTime(float timestep);
        virtual float Process(float timestep) override;
        virtual float GetAnimationDuration() const override;
        virtual float GetAnimationTimePos() const override;
        virtual void SetAnimationTimePos(float timePos) override;

        // WARNING: changing the names of these variables will break saved graphs
        int64_t *in_Animation = &DefaultAnimation;
        bool *in_Synchronize = &DefaultSynchronize;

        // Runtime defaults for the above inputs.  Editor defaults are set to the same values (see AnimationGraphNodes.cpp)
        // Individual graphs can override these defaults, in which case the values are saved in this->DefaultValuePlugs
        inline static int64_t DefaultAnimation = 0;
        inline static bool DefaultSynchronize = true;

        choc::value::Value out_Pose;

        float X = 0.0f;
        float Y = 0.0f;

    private:
        PoseTrackWriter m_TrackWriter;
        acl::decompression_context<acl::default_transform_decompression_settings> context;

        glm::vec3 m_RootTranslationEnd;
        glm::quat m_RootRotationEnd;

        AssetHandle m_PreviousAnimation = 0;
        const Almond::Animation *m_Animation = nullptr;

        float m_AnimationTimePos = 0.0f;
        float m_PreviousAnimationTimePos = 0.0f;
    };


    // Blend multiple animations together according to input coordinates in a 2D plane
    struct BlendSpace : public NodeProcessor
    {
        BlendSpace(const char *dbgName, const UUID &id, uint32_t poseSize);

        virtual void Init(const Skeleton *skeleton) override;
        virtual float Process(float timestep) override;
        virtual float GetAnimationDuration() const override;
        virtual float GetAnimationTimePos() const override;
        virtual void SetAnimationTimePos(float timePos) override;

        // WARNING: changing the names of these variables will break saved graphs
        float *in_X = &DefaultX;
        float *in_Y = &DefaultY;

        // Runtime defaults for the above inputs.  Editor defaults are set to the same values (see AnimationGraphNodes.cpp)
        // Individual graphs can override these defaults, in which case the values are saved in this->DefaultValuePlugs
        inline static float DefaultX = 0.0f;
        inline static float DefaultY = 0.0f;

        choc::value::Value out_Pose;

    private:
        void LerpPosition(float timestep);

        void Blend1(CDT::IndexSizeType i0, float timestep, CDT::IndexSizeType &previousI0,
                    CDT::IndexSizeType &previousI1, CDT::IndexSizeType &previousI2);
        void Blend2(CDT::IndexSizeType i0, CDT::IndexSizeType i1, float u, float v, float timestep,
                    CDT::IndexSizeType &previousI0, CDT::IndexSizeType &previousI1, CDT::IndexSizeType &previousI2);
        void Blend3(CDT::IndexSizeType i0, CDT::IndexSizeType i1, CDT::IndexSizeType i2, float u, float v, float w,
                    float timestep);

        CDT::Triangulation<float> m_Triangulation;
        std::vector<Scope<BlendSpaceVertex>> m_Vertices;

        CDT::IndexSizeType m_PreviousI0 = -1;
        CDT::IndexSizeType m_PreviousI1 = -1;
        CDT::IndexSizeType m_PreviousI2 = -1;

        float m_LerpSecondsPerUnitX = 0.0f; // 0 => instantly snap to new position
        float m_LerpSecondsPerUnitY = 0.0f;

        // Values from the last frame.
        // We do not need to recalculate if inputs are unchanged
        float m_LastX = -FLT_MAX;
        float m_LastY = -FLT_MAX;

        float m_U = 0.0f;
        float m_V = 0.0f;
        float m_W = 0.0f;

        const Skeleton *m_Skeleton;

        friend bool InitBlendSpace(BlendSpace *, const float, const float, const Prototype &, uint32_t);
    };


    // Blend two poses depending on a boolean condition.
    // Note that this node cannot "synchronize" the blend.
    // If you need synchronization, then use a node that blends animation clips rather than poses.
    // (such as BlendSpace or RangedBlend)
    struct ConditionalBlend : public NodeProcessor
    {
        ConditionalBlend(const char *dbgName, const UUID &id, uint32_t poseSize);

        virtual void Init(const Skeleton *) override;
        virtual float Process(float timestep) override;

        // WARNING: changing the names of these variables will break saved graphs
        Pose *in_BasePose = nullptr;
        bool *in_Condition = &DefaultCondition;
        float *in_Weight = &DefaultWeight;
        bool *in_Additive = &DefaultAdditive;
        int *in_BlendRootBone = &DefaultBone;
        float *in_BlendInDuration = &DefaultBlendInDuration;
        float *in_BlendOutDuration = &DefaultBlendOutDuration;

        // Runtime defaults for the above inputs.  Editor defaults are set to the same values (see AnimationGraphNodes.cpp)
        // Individual graphs can override these defaults, in which case the values are saved in this->DefaultValuePlugs
        inline static bool DefaultCondition = false;
        inline static float DefaultWeight = 1.0f;
        inline static bool DefaultAdditive = false;
        inline static int DefaultBone = 0;
        inline static float DefaultBlendInDuration = 0.1f;
        inline static float DefaultBlendOutDuration = 0.1f;

        choc::value::Value out_Pose;

    private:
        Ref<AnimationGraph> m_AnimationGraph = nullptr;
        const Skeleton *m_Skeleton = nullptr;
        float m_TransitionWeight = 0.0f;
        bool m_LastCondition = false;

        friend bool InitConditionalBlend(Ref<AnimationGraph>, ConditionalBlend *, const Prototype &);
    };


    // Blend a secondary pose into a base pose together depending on a trigger.
    // The secondary is automatically blended out when it has played through once.
    // Note that this node is cannot "synchronize" the blend.
    // If you need synchronization, then use a node that blends animation clips rather than poses.
    // (such as BlendSpace or RangedBlend)
    struct OneShot : public NodeProcessor
    {
        struct IDs
        {
            DECLARE_ID(Trigger);
            DECLARE_ID(Finished);

        private:
            IDs() = delete;
        };

        OneShot(const char *dbgName, const UUID &id, uint32_t poseSize);

        virtual void Init(const Skeleton *) override;
        virtual float Process(float timestep) override;

        // WARNING: changing the names of these variables will break saved graphs
        Pose *in_BasePose = nullptr;
        float *in_Weight = &DefaultWeight;
        bool *in_Additive = &DefaultAdditive;
        int *in_BlendRootBone = &DefaultBone;
        float *in_BlendInDuration = &DefaultBlendInDuration;
        float *in_BlendOutDuration = &DefaultBlendOutDuration;

        OutputEvent out_OnFinished;

        void Trigger(Identifier)
        {
            m_Trigger.SetDirty();
        }

        // Runtime defaults for the above inputs.  Editor defaults are set to the same values (see AnimationGraphNodes.cpp)
        // Individual graphs can override these defaults, in which case the values are saved in this->DefaultValuePlugs
        inline static float DefaultWeight = 1.0f;
        inline static bool DefaultAdditive = false;
        inline static int DefaultBone = 0;
        inline static float DefaultBlendInDuration = 0.1f;
        inline static float DefaultBlendOutDuration = 0.1f;

        choc::value::Value out_Pose;

    private:
        Ref<AnimationGraph> m_AnimationGraph = nullptr;
        const Skeleton *m_Skeleton = nullptr;
        float m_TriggeredDuration = 0.0f;
        Flag m_Trigger;
        bool m_Triggered = false;

        friend bool InitOneShot(Ref<AnimationGraph>, OneShot *, const Prototype &);
    };


    // Blend two poses together.
    // Given pose A, pose B and a blend parameter alpha, blend the two poses together.
    //
    // If additive is false it's a lerp:
    //    Result = (1 - alpha) * PoseA + alpha * PoseB
    //
    // If additive is true it's an additive blend:
    //    Result = PoseA + alpha * (PoseB - Rest Pose)
    //
    // The blend starts from the specified bone.
    // (Bones earlier in the hierarchy are just set to same as PoseA)
    struct PoseBlend : public NodeProcessor
    {
        PoseBlend(const char *dbgName, const UUID &id, uint32_t poseSize);

        virtual void Init(const Skeleton *) override;
        virtual float Process(float timestep) override;

        // WARNING: changing the names of these variables will break saved graphs
        Pose *in_PoseA = nullptr;
        Pose *in_PoseB = nullptr;
        float *in_Alpha = &DefaultAlpha;
        bool *in_Additive = &DefaultAdditive;
        int *in_Bone = &DefaultBone;

        // Runtime defaults for the above inputs.  Editor defaults are set to the same values (see AnimationGraphNodes.cpp)
        // Individual graphs can override these defaults, in which case the values are saved in this->DefaultValuePlugs
        inline static float DefaultAlpha = 0.0f;
        inline static bool DefaultAdditive = false;
        inline static int DefaultBone = 0;

        choc::value::Value out_Pose;

    private:
        const Skeleton *m_Skeleton = nullptr;
    };


    // Blend two animations together
    // Given animation A, animation B and a blend parameter, the animations are blended proportional to
    // where the blend parameter falls within the range [Range A, Range B]
    struct RangedBlend : public NodeProcessor
    {
        struct IDs
        {
            DECLARE_ID(LoopA);
            DECLARE_ID(LoopB);
            DECLARE_ID(FinishA);
            DECLARE_ID(FinishB);

        private:
            IDs() = delete;
        };

        RangedBlend(const char *dbgName, const UUID &id, uint32_t poseSize);

        virtual void Init(const Skeleton *) override;
        virtual float Process(float timestep) override;
        virtual void SetAnimationTimePos(float timePos) override;

        // WARNING: changing the names of these variables will break saved graphs
        int64_t *in_AnimationA = &DefaultAnimation;
        int64_t *in_AnimationB = &DefaultAnimation;
        float *in_PlaybackSpeedA = &DefaultPlaybackSpeed;
        float *in_OffsetA = &DefaultOffset;
        bool *in_LoopA = &DefaultLoop;
        float *in_PlaybackSpeedB = &DefaultPlaybackSpeed;
        float *in_OffsetB = &DefaultOffset;
        bool *in_LoopB = &DefaultLoop;
        bool *in_Synchronize = &DefaultSynchronize;
        float *in_RangeA = &DefaultRangeA;
        float *in_RangeB = &DefaultRangeB;
        float *in_Value = &DefaultValue;

        // Runtime defaults for the above inputs.  Editor defaults are set to the same values (see AnimationGraphNodes.cpp)
        // Individual graphs can override these defaults, in which case the values are saved in this->DefaultValuePlugs
        inline static int64_t DefaultAnimation = 0;
        inline static float DefaultPlaybackSpeed = 1.0f;
        inline static bool DefaultSynchronize = true;
        inline static float DefaultOffset = 0.0f;
        inline static bool DefaultLoop = true;
        inline static float DefaultRangeA = 0.0f;
        inline static float DefaultRangeB = 1.0f;
        inline static float DefaultValue = 0.0f;

        OutputEvent out_OnFinishA;
        OutputEvent out_OnLoopA;
        OutputEvent out_OnFinishB;
        OutputEvent out_OnLoopB;
        choc::value::Value out_Pose;

    private:
        choc::value::Value m_PoseValueA;
        choc::value::Value m_PoseValueB;
        Pose *m_PoseA;
        Pose *m_PoseB;
        Transform *m_BoneTransformsA = nullptr;
        Transform *m_BoneTransformsB = nullptr;

        PoseTrackWriter m_TrackWriterA;
        acl::decompression_context<acl::default_transform_decompression_settings> contextA;

        PoseTrackWriter m_TrackWriterB;
        acl::decompression_context<acl::default_transform_decompression_settings> contextB;

        glm::vec3 m_RootTranslationEndA;
        glm::quat m_RootRotationEndA;
        glm::vec3 m_RootTranslationEndB;
        glm::quat m_RootRotationEndB;

        AssetHandle m_PreviousAnimationA = 0;
        const Animation *m_AnimationA = nullptr;
        AssetHandle m_PreviousAnimationB = 0;
        const Animation *m_AnimationB = nullptr;

        const Skeleton *m_Skeleton = nullptr;

        float m_AnimationTimePosA = 0.0f;
        float m_PreviousAnimationTimePosA = 0.0f;
        float m_PreviousOffsetA = 0.0f;

        float m_AnimationTimePosB = 0.0f;
        float m_PreviousAnimationTimePosB = 0.0f;
        float m_PreviousOffsetB = 0.0f;

        bool m_IsFinishedA = false;
        bool m_IsFinishedB = false;
    };
} // namespace Almond::AnimationGraph


DESCRIBE_NODE(Almond::AnimationGraph::BlendSpace,
              NODE_INPUTS(
                  &Almond::AnimationGraph::BlendSpace::in_X,
                  &Almond::AnimationGraph::BlendSpace::in_Y),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::BlendSpace::out_Pose)
    );


DESCRIBE_NODE(Almond::AnimationGraph::BlendSpaceVertex,
              NODE_INPUTS(
                  &Almond::AnimationGraph::BlendSpaceVertex::in_Animation,
                  &Almond::AnimationGraph::BlendSpaceVertex::in_Synchronize),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::BlendSpaceVertex::out_Pose)
    );


DESCRIBE_NODE(Almond::AnimationGraph::ConditionalBlend,
              NODE_INPUTS(
                  &Almond::AnimationGraph::ConditionalBlend::in_BasePose,
                  &Almond::AnimationGraph::ConditionalBlend::in_Condition,
                  &Almond::AnimationGraph::ConditionalBlend::in_Weight,
                  &Almond::AnimationGraph::ConditionalBlend::in_Additive,
                  &Almond::AnimationGraph::ConditionalBlend::in_BlendRootBone,
                  &Almond::AnimationGraph::ConditionalBlend::in_BlendInDuration,
                  &Almond::AnimationGraph::ConditionalBlend::in_BlendOutDuration),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::ConditionalBlend::out_Pose)
    );


DESCRIBE_NODE(Almond::AnimationGraph::OneShot,
              NODE_INPUTS(
                  &Almond::AnimationGraph::OneShot::in_BasePose,
                  &Almond::AnimationGraph::OneShot::Trigger,
                  &Almond::AnimationGraph::OneShot::in_Weight,
                  &Almond::AnimationGraph::OneShot::in_Additive,
                  &Almond::AnimationGraph::OneShot::in_BlendRootBone,
                  &Almond::AnimationGraph::OneShot::in_BlendInDuration,
                  &Almond::AnimationGraph::OneShot::in_BlendOutDuration),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::OneShot::out_OnFinished,
                  &Almond::AnimationGraph::OneShot::out_Pose)

    );


DESCRIBE_NODE(Almond::AnimationGraph::PoseBlend,
              NODE_INPUTS(
                  &Almond::AnimationGraph::PoseBlend::in_PoseA,
                  &Almond::AnimationGraph::PoseBlend::in_PoseB,
                  &Almond::AnimationGraph::PoseBlend::in_Alpha,
                  &Almond::AnimationGraph::PoseBlend::in_Additive,
                  &Almond::AnimationGraph::PoseBlend::in_Bone),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::PoseBlend::out_Pose)
    );


DESCRIBE_NODE(Almond::AnimationGraph::RangedBlend,
              NODE_INPUTS(
                  &Almond::AnimationGraph::RangedBlend::in_AnimationA,
                  &Almond::AnimationGraph::RangedBlend::in_AnimationB,
                  &Almond::AnimationGraph::RangedBlend::in_PlaybackSpeedA,
                  &Almond::AnimationGraph::RangedBlend::in_OffsetA,
                  &Almond::AnimationGraph::RangedBlend::in_LoopA,
                  &Almond::AnimationGraph::RangedBlend::in_PlaybackSpeedB,
                  &Almond::AnimationGraph::RangedBlend::in_OffsetB,
                  &Almond::AnimationGraph::RangedBlend::in_LoopB,
                  &Almond::AnimationGraph::RangedBlend::in_Synchronize,
                  &Almond::AnimationGraph::RangedBlend::in_RangeA,
                  &Almond::AnimationGraph::RangedBlend::in_RangeB,
                  &Almond::AnimationGraph::RangedBlend::in_Value),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::RangedBlend::out_OnFinishA,
                  &Almond::AnimationGraph::RangedBlend::out_OnLoopA,
                  &Almond::AnimationGraph::RangedBlend::out_OnFinishB,
                  &Almond::AnimationGraph::RangedBlend::out_OnLoopB,
                  &Almond::AnimationGraph::RangedBlend::out_Pose)
    );


#undef DECLARE_ID
