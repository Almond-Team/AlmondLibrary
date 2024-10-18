#pragma once

#include "Almond/Animation/Animation.h"
#include "Almond/Animation/Skeleton.h"
#include "Almond/Core/Base.h"

#include <assimp/scene.h>

#include <string_view>
#include <vector>

namespace Almond::AssimpAnimationImporter
{
#ifdef AL_DIST
    Scope<Skeleton> ImportSkeleton(const std::string_view filename) { return nullptr; }
    Scope<Skeleton> ImportSkeleton(const aiScene* scene) { return nullptr; }

    std::vector<std::string> GetAnimationNames(const aiScene* scene) { return std::vector<std::string>(); }
    uint32_t GetAnimationIndex(const aiScene* scene, const std::string_view animationName) { return ~0; }

    Scope<Animation> ImportAnimation(const aiScene* scene, const std::string_view animationName, const Skeleton& skeleton, const bool extractRootMotion, uint32_t rootBoneIndex, const glm::bvec3& rootTranslationMask, const glm::bvec3& rootRotationMask, bool discardRootBone) { return nullptr; }
#else
    Scope<Skeleton> ImportSkeleton(std::string_view filename);
    Scope<Skeleton> ImportSkeleton(const aiScene* scene);

    std::vector<std::string> GetAnimationNames(const aiScene* scene);
    uint32_t GetAnimationIndex(const aiScene* scene, std::string_view animationName);

    Scope<Animation> ImportAnimation(const aiScene* scene, const uint32_t animationIndex, const Skeleton& skeleton, const bool extractRootMotion, uint32_t rootBoneIndex, const glm::bvec3& rootTranslationMask, const glm::bvec3& rootRotationMask, bool discardRootMotion);
#endif
}
