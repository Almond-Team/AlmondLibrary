#pragma once

#include "Almond/Renderer/Mesh.h"

#include <filesystem>

namespace Almond
{
#ifdef AL_DIST
    class AssimpMeshImporter
    {
    public:
        AssimpMeshImporter(const std::filesystem::path& path) {}

        Ref<MeshSource> ImportToMeshSource() { return nullptr; }
        bool ImportSkeleton(Scope<Skeleton>& skeleton) { return false; }
        bool ImportAnimation(const std::string_view animationName, const Skeleton& skeleton, const bool isMaskedRootMotion, const glm::vec3& rootTranslationMask, float rootRotationMask, Scope<Animation>& animation) { return false; }
        bool IsCompatibleSkeleton(const std::string_view animationName, const Skeleton& skeleton) { return false; }
        uint32_t GetAnimationCount() { return 0; }
    private:
        void TraverseNodes(Ref<MeshSource> meshSource, void* assimpNode, uint32_t nodeIndex, const glm::mat4& parentTransform = glm::mat4(1.0f), uint32_t level = 0) {}
    private:
        const std::filesystem::path m_Path;
    };
#else
    class AssimpMeshImporter
    {
    public:
        AssimpMeshImporter(const std::filesystem::path& path);

        Ref<MeshSource> ImportToMeshSource();
        bool ImportSkeleton(Scope<Skeleton>& skeleton) const;
        bool ImportAnimation(std::string_view animationName, const Skeleton& skeleton, bool isMaskedRootMotion,
                             const glm::vec3& rootTranslationMask, float rootRotationMask,
                             Scope<Animation>& animation) const;
        bool IsCompatibleSkeleton(std::string_view animationName, const Skeleton& skeleton) const;
        uint32_t GetAnimationCount() const;

    private:
        void TraverseNodes(Ref<MeshSource> meshSource, void* assimpNode, uint32_t nodeIndex,
                           const glm::mat4& parentTransform = glm::mat4(1.0f), uint32_t level = 0);
        const std::filesystem::path m_Path;
    };
#endif
}
