#pragma once

#include "Almond/Core/Base.h"
#include "Almond/Renderer/Mesh.h"
#include "Almond/Asset/MeshColliderAsset.h"
#include "PhysicsTypes.h"

namespace Almond
{
    enum class MeshColliderType : uint8_t { Triangle = 0, Convex = 1, None = 3 };

    struct SubmeshColliderData
    {
        Buffer ColliderData;
        glm::mat4 Transform;
    };

    struct MeshColliderData
    {
        std::vector<SubmeshColliderData> Submeshes;
        MeshColliderType Type;
    };

    struct CachedColliderData
    {
        MeshColliderData SimpleColliderData;
        MeshColliderData ComplexColliderData;
    };

    // .hmc file format
    struct AlmondPhysicsMesh
    {
        const char Header[9] = "AlmondMC";
        MeshColliderType Type;
        uint32_t SubmeshCount;
    };

    class MeshCookingFactory : public RefCounted
    {
    public:
        ~MeshCookingFactory() override = default;

        virtual void Init() = 0;
        virtual void Shutdown() = 0;

        virtual std::pair<ECookingResult, ECookingResult> CookMesh(Ref<MeshColliderAsset> colliderAsset,
                                                                   bool invalidateOld = false) = 0;
        std::pair<ECookingResult, ECookingResult> CookMesh(const AssetHandle& colliderHandle,
                                                           bool invalidateOld = false);

    protected:
        bool SerializeMeshCollider(const std::filesystem::path& filepath, MeshColliderData& meshData);
        MeshColliderData DeserializeMeshCollider(const std::filesystem::path& filepath);
    };
}
