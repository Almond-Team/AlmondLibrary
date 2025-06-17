#include "alpch.h"
#include "IKNodes.h"

#include "Almond/Debug/Profiler.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/common.hpp>
#include <glm/gtx/norm.hpp>
#include <glm/gtx/quaternion.hpp>

namespace Almond::AnimationGraph
{
    static glm::vec3 TransformVector(const Transform &t, const glm::vec3 &v)
    {
        return t.Rotation * (t.Scale * v);
    }

    static glm::vec3 TransformPoint(const Transform &t, const glm::vec3 &v)
    {
        return t.Rotation * (t.Scale * v) + t.Translation;
    }

    // Convert transform for specified bone from bone-space to model-spaceAdd commentMore actions
    // Remember: boneTransform 0 is the root motion, which is not part of the skeleton.  Skeleton bones are 1..num bones.
    static Transform GetModelSpaceBoneTransform(const uint32_t boneIndex, const Pose *pose, const Skeleton *skeleton)
    {
        AL_CORE_ASSERT(boneIndex < pose->NumBones - 1, "bone index out of range in GetModelSpaceBoneTransform()!");
        const Transform *boneTransforms = pose->GetBoneTransforms();
        Transform modelSpaceTransform = boneTransforms[boneIndex + 1];
        uint32_t parentBoneIndex = skeleton->GetParentBoneIndex(boneIndex);
        while (parentBoneIndex != Skeleton::NullIndex)
        {
            modelSpaceTransform = boneTransforms[parentBoneIndex + 1] * modelSpaceTransform;
            parentBoneIndex = skeleton->GetParentBoneIndex(parentBoneIndex);
        }

        return modelSpaceTransform;
    }

    // Convert pose to model-space matrices in a single pass
    // Remember: boneTransform 0 is the root motion, which is not part of the skeleton.  Skeleton bones are 1..num bones.
    static std::vector<Transform> GetModelSpaceBoneTransforms(const Pose *pose, const Skeleton *skeleton)
    {
        uint32_t N = pose->NumBones;
        std::vector<Transform> modelSpaceTransforms(N - 1);
        const Transform *boneTransforms = pose->GetBoneTransforms();
        modelSpaceTransforms[0] = boneTransforms[1];
        for (uint32_t i = 2; i < N; ++i)
        {
            uint32_t boneIndex = i - 1;
            modelSpaceTransforms[boneIndex] = modelSpaceTransforms[skeleton->GetParentBoneIndex(boneIndex)] *
                boneTransforms[i];
        }
        return modelSpaceTransforms;
    }


    // When there's an offset, the forward vector needs to be recomputed.
    // The idea is to find the vector that will allow the point at offset position
    // to aim at target position. This vector starts at joint position. It ends on a
    // line perpendicular to pivot-offset line, at the intersection with the sphere
    // defined by target position (centered on joint position). See geogebra
    // diagram: media/doc/src/ik_aim_offset.ggb
    static bool ComputeOffsettedForward(glm::vec3 forward, glm::vec3 offset, glm::vec3 target,
                                        glm::vec3 *offsettedForward)
    {
        // AO is projected offset vector onto the normalized forward vector.
        const float AOl = dot(forward, offset);

        // Compute square length of ac using Pythagorean theorem.
        const float ACl2 = length2(offset) - AOl * AOl;

        // Square length of target vector, aka circle radius.
        const float r2 = length2(target);

        // If offset is outside of the sphere defined by target length, the target isn't reachable.
        if (ACl2 > r2)
        {
            return false;
        }

        // AIl is the length of the vector from offset to sphere intersection.
        const float AIl = glm::sqrt(r2 - ACl2);

        // The distance from offset position to the intersection with the sphere is
        // (AIl - AOl) Intersection point on the sphere can thus be computed.
        *offsettedForward = offset + (AIl - AOl) * forward;

        return true;
    }


    static glm::quat FromAxisAndCosAngle(const glm::vec3 &axis, float cosAngle)
    {
        AL_CORE_ASSERT(glm::length2(axis) > 0.00001f, "Axis is too small in FromAxisAndCosAngle()");
        AL_CORE_ASSERT(cosAngle >= -1.0f && cosAngle <= 1.0f, "cosAngle out of range in FromAxisAndCosAngle()");

        const float halfCos2 = 0.5f * (1.0f + cosAngle);
        const float halfSin2 = 1.0f - halfCos2;
        const glm::vec2 halfSinCos2(halfSin2, halfCos2);
        const glm::vec2 halfSinCos = sqrt(halfSinCos2);
        return {halfSinCos.y, halfSinCos.x * axis};
    }


    AimIK::AimIK(const char *dbgName, const UUID &id, uint32_t poseSize) :
        NodeProcessor(dbgName, id)
        , out_Pose(GetPoseValue(poseSize))
    {
        EndpointUtilities::RegisterEndpoints(this);
    }


    void AimIK::Init(const Skeleton *skeleton)
    {
        EndpointUtilities::InitializeInputs(this);

        m_Skeleton = skeleton;
    }


    float AimIK::Process(float timestep)
    {
        AL_PROFILE_FUNC();

        Pose *result = static_cast<Pose *>(out_Pose.getRawData());

        if (in_Pose)
        {
            memcpy(result, in_Pose, sizeof(Pose) + sizeof(Transform) * std::min(in_Pose->NumBones, result->NumBones));
        }

        if (*in_ChainLength <= 0 || !m_Skeleton)
        {
            return 0.0f;
        }

        Transform *resultBoneTransforms = result->GetBoneTransforms();
        std::vector<Transform> boneTransforms = GetModelSpaceBoneTransforms(result, m_Skeleton);

        // Aim IK translated from ozz::animation and related sample code
        // https://guillaumeblanc.github.io/ozz-animation/

        // The algorithm iteratively updates from the first joint (closer to the
        // head) to the last (the further ancestor, closer to the pelvis). Joints
        // order is already validated. For the first joint, aim IK is applied with
        // the global forward and offset, so the forward vector aligns in direction
        // of the target. If a weight lower that 1 is provided to the first joint,
        // then it will not fully align to the target. In this case further joint
        // will need to be updated. For the remaining joints, forward vector and
        // offset position are computed in each joint local-space, before IK is
        // applied:
        // 1. Rotates forward and offset position based on the result of the
        // previous joint IK.
        // 2. Brings forward and offset back in joint local-space.
        // Aim is iteratively applied up to the last selected joint of the
        // hierarchy. A weight of 1 is given to the last joint so we can guarantee
        // target is reached. Note that model-space transform of each joint doesn't
        // need to be updated between each pass, as joints are ordered from child to
        // parent.
        uint32_t prevBone = Skeleton::NullIndex;
        uint32_t bone = *in_Bone;

        glm::vec3 offset;
        glm::vec3 forward;
        glm::quat correction;
        int i = 0;
        while ((i < *in_ChainLength) && (bone != Skeleton::NullIndex))
        {
            // TODO: check for singular matrix
            Transform invBoneTransform = boneTransforms[bone].Inverse();
            glm::vec3 up = TransformVector(invBoneTransform, *in_PoleVector);

            // Setup offset and forward vector for the current joint being processed.
            if (i == 0)
            {
                // First joint, uses global forward and offset.
                offset = *in_AimOffset;
                forward = *in_AimAxis;
            }
            else
            {
                // Applies previous correction to "forward" and "offset", before bringing them to model-space
                const glm::vec3 correctedForward = TransformVector(boneTransforms[prevBone], correction * forward);
                const glm::vec3 correctedOffset = TransformPoint(boneTransforms[prevBone], correction * offset);

                // Brings "forward" and "offset" to bone-space
                forward = TransformVector(invBoneTransform, correctedForward);
                offset = TransformPoint(invBoneTransform, correctedOffset);
            }

            // Computes joint to target vector, in bone space.
            const glm::vec3 boneToTarget = TransformPoint(invBoneTransform, *in_Target);
            const float boneToTargetLen2 = glm::length2(boneToTarget);

            // Recomputes forward vector to account for offset.
            // If the offset is further than target, it won't be reachable.
            glm::vec3 offsettedForward;
            correction = glm::identity<glm::quat>();
            if (boneToTargetLen2 > 0.0000001 && ComputeOffsettedForward(forward, offset, boneToTarget,
                                                                        &offsettedForward))
            {
                // Calculates boneToTargetRotation quaternion which solves for offsetted_forward vector rotating onto the target.
                const glm::quat boneToTargetRotation(offsettedForward, boneToTarget);

                // Calculates rotate_plane quaternion which aligns joint up to the pole vector.
                const glm::vec3 correctedUp = boneToTargetRotation * up;

                // Compute (and normalize) reference and pole planes normals.
                const glm::vec3 poleVector = TransformVector(invBoneTransform, {0.0f, 1.0f, 0.0f});
                // TODO: should model-space pole vector be a parameter?
                const glm::vec3 refBoneNormal = glm::cross(poleVector, boneToTarget);
                const glm::vec3 boneNormal = glm::cross(correctedUp, boneToTarget);
                const float refBoneNormalLen2 = glm::length2(refBoneNormal);
                const float boneNormalLen2 = glm::length2(boneNormal);

                glm::vec3 planeRotationAxis;
                glm::quat planeRotation;
                // Computing rotation axis and plane require valid normals.
                if ((boneToTargetLen2 > 0.0000001) && (boneNormalLen2 > 0.0000001) && (refBoneNormalLen2 > 0.0000001))
                {
                    const glm::vec3 rsqrts = glm::inversesqrt(
                        glm::vec3{boneToTargetLen2, boneNormalLen2, refBoneNormalLen2});

                    // Computes rotation axis, which is either boneToTarget or // -boneToTarget depending on a rotation direction.
                    planeRotationAxis = rsqrts.x * boneToTarget;

                    // Computes angle cosine between the 2 normalized plane normals.
                    const float planeRotationCosAngle = glm::clamp(
                        glm::dot(boneNormal * rsqrts.y, refBoneNormal * rsqrts.z), -1.0f, 1.0f);
                    const bool axisFlip = glm::dot(refBoneNormal, correctedUp) < 0.0f;
                    const glm::vec3 planeRotationAxisFlipped = axisFlip ? -planeRotationAxis : planeRotationAxis;

                    // Builds quaternion along the rotation axis.
                    planeRotation = FromAxisAndCosAngle(planeRotationAxisFlipped, planeRotationCosAngle);
                }
                else
                {
                    planeRotationAxis = boneToTarget * glm::inversesqrt(boneToTargetLen2);
                    planeRotation = glm::identity<glm::quat>();
                }

                correction = planeRotation * boneToTargetRotation;

                // Fix up quaternions so w is always positive, which is required for NLerp
                // (with identity quaternion) to lerp the shortest path.
                correction *= correction.w < 0.0f ? -1.0f : 1.0f;

                float weight = (i == *in_ChainLength - 1) ? 1.0f : *in_ChainFactor;
                if (weight < 1.0f)
                {
                    // NLerp start and mid joint rotations.
                    correction = glm::normalize(glm::mix(glm::identity<glm::quat>(), correction, weight));
                }
            }

            // apply correction to pose.
            resultBoneTransforms[bone + 1].Rotation = correction * resultBoneTransforms[bone + 1].Rotation;

            prevBone = bone;
            bone = m_Skeleton->GetParentBoneIndex(bone);
            ++i;
        }

        return 0.0f;
    }


    LimbIK::LimbIK(const char *dbgName, UUID id, uint32_t poseSize) :
        NodeProcessor(dbgName, id)
        , out_Pose(GetPoseValue(poseSize))
    {
        EndpointUtilities::RegisterEndpoints(this);
    }


    void LimbIK::Init(const Skeleton *skeleton)
    {
        EndpointUtilities::InitializeInputs(this);
        m_Skeleton = skeleton;
    }


    float LimbIK::Process(float timestep)
    {
        AL_PROFILE_FUNC();

        Pose *result = static_cast<Pose *>(out_Pose.getRawData());

        if (in_Pose)
        {
            memcpy(result, in_Pose, sizeof(Pose) + sizeof(Transform) * std::min(in_Pose->NumBones, result->NumBones));
        }

        if (*in_ChainLength <= 0 || !m_Skeleton)
        {
            return 0.0f;
        }

        Transform *resultBoneTransforms = result->GetBoneTransforms();
        std::vector<Transform> modelSpaceBoneTransforms = GetModelSpaceBoneTransforms(result, m_Skeleton);

        uint32_t boneIndex = *in_Bone;

        if (boneIndex != m_PreviousBoneIndex)
        {
            // Chain length for the solver is all of the bones in the IK chain + 1 more for the tip of the end-effector bone.
            m_ChainLength = *in_ChainLength + 1;

            m_BoneIndices.resize(m_ChainLength);
            m_BoneLengths.resize(m_ChainLength);
            m_BoneTranslations.resize(m_ChainLength);
            m_BoneIndices[m_ChainLength - 1] = boneIndex;
            for (uint32_t i = m_ChainLength - 1; i > 0; --i)
            {
                m_BoneIndices[i - 1] = boneIndex;
                m_BoneLengths[i] = m_Skeleton->GetBoneLength(boneIndex);
                boneIndex = m_Skeleton->GetParentBoneIndex(boneIndex);
            }
            m_BoneLengths[0] = 0.0f;
            m_PreviousBoneIndex = boneIndex;
        }

        for (uint32_t i = 0; i < m_ChainLength - 1; ++i)
        {
            m_BoneTranslations[i] = modelSpaceBoneTransforms[m_BoneIndices[i]].Translation;
        }

        // set final "bone" translation to the tip of the last bone.
        glm::vec3 tipTranslation = TransformVector(modelSpaceBoneTransforms[m_BoneIndices[m_ChainLength - 1]],
                                                   glm::vec3{0.0f, m_BoneLengths[m_ChainLength - 1], 0.0f});
        m_BoneTranslations.back() = m_BoneTranslations[m_ChainLength - 2] + tipTranslation;

        glm::vec3 basePosition = m_BoneTranslations[0];
        glm::vec3 endPosition = m_BoneTranslations.back();

        // Use FABRIK algorithm to move end effector to target (as far as possible)
        for (uint32_t i = 0; i < m_MaxIterations; ++i)
        {
            if (glm::length2(m_BoneTranslations.back() - *in_Target) < m_ConvergenceThreshold)
            {
                break;
            }

            // Solve it backwards
            m_BoneTranslations.back() = *in_Target;
            for (uint32_t i = m_ChainLength - 1; i > 0; --i)
            {
                const glm::vec3 targetToBone = m_BoneTranslations[i - 1] - m_BoneTranslations[i];
                const float targetToBoneLen = glm::length(targetToBone);
                if (targetToBoneLen > m_ConvergenceThreshold)
                {
                    m_BoneTranslations[i - 1] = m_BoneTranslations[i] + (targetToBone / targetToBoneLen) * m_BoneLengths
                        [i];
                }
                else
                {
                    m_BoneTranslations[i - 1] = m_BoneTranslations[i];
                }
            }

            // Solve forwards
            m_BoneTranslations[0] = basePosition;
            for (uint32_t i = 1; i < m_ChainLength; ++i)
            {
                const glm::vec3 boneToTarget = m_BoneTranslations[i] - m_BoneTranslations[i - 1];
                const float boneToTargetLen = glm::length(boneToTarget);
                if (boneToTargetLen > m_ConvergenceThreshold)
                {
                    m_BoneTranslations[i] = m_BoneTranslations[i - 1] + (boneToTarget / boneToTargetLen) * m_BoneLengths
                        [i];
                }
                else
                {
                    m_BoneTranslations[i] = m_BoneTranslations[i - 1];
                }
            }
        }

        uint32_t parentBoneIndex = m_Skeleton->GetParentBoneIndex(m_BoneIndices[0]);
        Transform parentTransform = parentBoneIndex == Skeleton::NullIndex
            ? Transform::Identity
            : GetModelSpaceBoneTransform(parentBoneIndex, result, m_Skeleton);
        uint32_t N = m_ChainLength - 1;
        for (uint32_t i = 0; i < N; ++i)
        {
            uint32_t thisIndex = m_BoneIndices[i] + 1;
            uint32_t nextIndex = m_BoneIndices[i + 1] + 1;
            Transform thisTransform = parentTransform * resultBoneTransforms[thisIndex];
            Transform nextTransform = thisTransform * ((nextIndex == thisIndex)
                ? Transform{glm::vec3{0.0f, m_BoneLengths[m_ChainLength - 1], 0.0f}, glm::identity<glm::quat>(),
                            glm::one<glm::vec3>()}
                : resultBoneTransforms[nextIndex]);

            auto invRotation = glm::conjugate(thisTransform.Rotation);
            auto toNext = Utils::Animation::SafeNormalize(
                invRotation * (nextTransform.Translation - thisTransform.Translation));
            auto toTarget = Utils::Animation::SafeNormalize(
                invRotation * (m_BoneTranslations[i + 1] - thisTransform.Translation));

            resultBoneTransforms[thisIndex].Rotation *= glm::rotation(toNext, toTarget);

            parentTransform *= resultBoneTransforms[thisIndex];
        }

        return 0.0f;
    }
}
