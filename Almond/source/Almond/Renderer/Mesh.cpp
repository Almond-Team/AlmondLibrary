#include "alpch.h"
#include "Mesh.h"

#include "Almond/Debug/Profiler.h"
#include "Almond/Math/Math.h"
#include "Almond/Renderer/Renderer.h"
#include "Almond/Library/Library.h"
#include "Almond/Asset/AssimpMeshImporter.h"
#include "Almond/Asset/AssetManager.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/quaternion.hpp>

#include "imgui/imgui.h"

#include <filesystem>

#include "Almond/Audio/AudioEvents/AudioCommandRegistry.h"

namespace Almond
{
#define MESH_DEBUG_LOG 0
#if MESH_DEBUG_LOG
#define AL_MESH_LOG(...) AL_CORE_TRACE_TAG("Mesh", __VA_ARGS__)
#define AL_MESH_ERROR(...) AL_CORE_ERROR_TAG("Mesh", __VA_ARGS__)
#else
#define AL_MESH_LOG(...)
#define AL_MESH_ERROR(...)
#endif

    ////////////////////////////////////////////////////////
    // MeshSource //////////////////////////////////////////
    ////////////////////////////////////////////////////////
    MeshSource::MeshSource(const std::vector<Vertex>& vertices, const std::vector<Index>& indices,
                           const glm::mat4& transform)
        : m_Vertices(vertices), m_Indices(indices)
    {
        // Generate a new asset handle
        Handle = {};

        Submesh submesh;
        submesh.BaseVertex = 0;
        submesh.BaseIndex = 0;
        submesh.IndexCount = static_cast<uint32_t>(indices.size()) * 3u;
        submesh.Transform = transform;
        m_Submeshes.push_back(submesh);

        m_VertexBuffer = VertexBuffer::Create(m_Vertices.data(),
                                              static_cast<uint32_t>(m_Vertices.size() * sizeof(Vertex)));
        m_IndexBuffer = IndexBuffer::Create(m_Indices.data(), static_cast<uint32_t>(m_Indices.size() * sizeof(Index)));

        // Calculate bounding box
        m_BoundingBox.Min = {FLT_MAX, FLT_MAX, FLT_MAX};
        m_BoundingBox.Max = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
        for (size_t i = 0; i < m_Vertices.size(); i++)
        {
            const Vertex& vertex = m_Vertices[i];
            m_BoundingBox.Min.x = glm::min(vertex.Position.x, m_BoundingBox.Min.x);
            m_BoundingBox.Min.y = glm::min(vertex.Position.y, m_BoundingBox.Min.y);
            m_BoundingBox.Min.z = glm::min(vertex.Position.z, m_BoundingBox.Min.z);
            m_BoundingBox.Max.x = glm::max(vertex.Position.x, m_BoundingBox.Max.x);
            m_BoundingBox.Max.y = glm::max(vertex.Position.y, m_BoundingBox.Max.y);
            m_BoundingBox.Max.z = glm::max(vertex.Position.z, m_BoundingBox.Max.z);
        }
    }

    MeshSource::MeshSource(const std::vector<Vertex>& vertices, const std::vector<Index>& indices,
                           const std::vector<Submesh>& submeshes)
        : m_Submeshes(submeshes), m_Vertices(vertices), m_Indices(indices)
    {
        // Generate a new asset handle
        Handle = {};

        m_VertexBuffer = VertexBuffer::Create(m_Vertices.data(),
                                              static_cast<uint32_t>(m_Vertices.size() * sizeof(Vertex)));
        m_IndexBuffer = IndexBuffer::Create(m_Indices.data(), static_cast<uint32_t>(m_Indices.size() * sizeof(Index)));

        // Calculate bounding box
        m_BoundingBox.Min = {FLT_MAX, FLT_MAX, FLT_MAX};
        m_BoundingBox.Max = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
        for (size_t i = 0; i < m_Vertices.size(); i++)
        {
            const Vertex& vertex = m_Vertices[i];
            m_BoundingBox.Min.x = glm::min(vertex.Position.x, m_BoundingBox.Min.x);
            m_BoundingBox.Min.y = glm::min(vertex.Position.y, m_BoundingBox.Min.y);
            m_BoundingBox.Min.z = glm::min(vertex.Position.z, m_BoundingBox.Min.z);
            m_BoundingBox.Max.x = glm::max(vertex.Position.x, m_BoundingBox.Max.x);
            m_BoundingBox.Max.y = glm::max(vertex.Position.y, m_BoundingBox.Max.y);
            m_BoundingBox.Max.z = glm::max(vertex.Position.z, m_BoundingBox.Max.z);
        }
    }

    MeshSource::~MeshSource()
    {
    }

    static std::string LevelToSpaces(uint32_t level)
    {
        std::string result = "";
        for (uint32_t i = 0; i < level; i++)
            result += "--";
        return result;
    }

    void MeshSource::DumpVertexBuffer() const
    {
        // TODO: Convert to ImGui
        AL_MESH_LOG("------------------------------------------------------");
        AL_MESH_LOG("Vertex Buffer Dump");
        AL_MESH_LOG("Mesh: {0}", m_FilePath);
        for (size_t i = 0; i < m_Vertices.size(); i++)
        {
            auto& vertex = m_Vertices[i];
            AL_MESH_LOG("Vertex: {0}", i);
            AL_MESH_LOG("Position: {0}, {1}, {2}", vertex.Position.x, vertex.Position.y, vertex.Position.z);
            AL_MESH_LOG("Normal: {0}, {1}, {2}", vertex.Normal.x, vertex.Normal.y, vertex.Normal.z);
            AL_MESH_LOG("Binormal: {0}, {1}, {2}", vertex.Binormal.x, vertex.Binormal.y, vertex.Binormal.z);
            AL_MESH_LOG("Tangent: {0}, {1}, {2}", vertex.Tangent.x, vertex.Tangent.y, vertex.Tangent.z);
            AL_MESH_LOG("TexCoord: {0}, {1}", vertex.Texcoord.x, vertex.Texcoord.y);
            AL_MESH_LOG("--");
        }
        AL_MESH_LOG("------------------------------------------------------");
    }


    // TODO (0x): this is temporary.. and will eventually be replaced with some kind of skeleton retargeting
    bool MeshSource::IsCompatibleSkeleton(const std::string_view animationName, const Skeleton& skeleton) const
    {
        if (!m_Skeleton)
        {
            AL_CORE_VERIFY(!m_Runtime);
            auto path = Library::GetEditorAssetManager()->GetFileSystemPath(Handle);
            AssimpMeshImporter importer(path);
            return importer.IsCompatibleSkeleton(animationName, skeleton);
        }

        return m_Skeleton->GetBoneNames() == skeleton.GetBoneNames();
    }


    std::vector<std::string> MeshSource::GetAnimationNames() const
    {
        return m_AnimationNames;
    }


    const Animation* MeshSource::GetAnimation(const std::string& animationName, const Skeleton& skeleton,
                                              bool isMaskedRootMotion, const glm::vec3& rootTranslationMask,
                                              float rootRotationMask) const
    {
        // Note: It's possible that the same animation could be requested but with different root motion parameters.
        //       This is pretty edge-case, and not currently supported!
        if (auto it = std::ranges::find(m_AnimationNames, animationName); it != m_AnimationNames
            .end())
        {
            auto& animation = m_Animations[it - m_AnimationNames.begin()];
            if (!animation)
            {
                // Deferred load of animations.
                // We cannot load them earlier (e.g. in MeshSource constructor) for two reasons:
                // 1) Assimp does not import bones (and hence no skeleton) if the mesh source file contains only animations (and no skin)
                //    This means we need to wait until we know what the skeleton is before we can load the animations.
                // 2) We don't have any way to pass the root motion parameters to the mesh source constructor
                AL_CORE_VERIFY(!m_Runtime);
                auto path = Library::GetEditorAssetManager()->GetFileSystemPath(Handle);
                AssimpMeshImporter importer(path);
                importer.ImportAnimation(animationName, skeleton, isMaskedRootMotion, rootTranslationMask,
                                         rootRotationMask, animation);
            }
            return animation.get(); // Note: (0x) could still be nullptr (e.g. if import, above, failed.)
        }
        AL_CONSOLE_LOG_ERROR("Animation {0} not found in mesh source {1}!  Please reload the asset.", animationName,
                             m_FilePath);
        return nullptr;
    }


    Mesh::Mesh(const AssetHandle& meshSource, bool generateColliders)
        : m_MeshSource(meshSource)
          , m_GenerateColliders(generateColliders)
    {
        // Generate a new asset handle
        Handle = {};

        // Make sure to create material table even if meshsource asset cannot be retrieved
        // (this saves having to keep checking mesh->m_Materials is not null elsewhere in the code)
        m_Materials = Ref<MaterialTable>::Create(0);

        if (auto meshSourceAsset = AssetManager::GetAsset<MeshSource>(meshSource); meshSourceAsset)
        {
            SetSubmeshes({}, meshSourceAsset);

            const std::vector<AssetHandle>& meshMaterials = meshSourceAsset->GetMaterials();
            for (size_t i = 0; i < meshMaterials.size(); i++)
                m_Materials->SetMaterial(static_cast<uint32_t>(i), meshMaterials[i]);
        }
    }

    Mesh::Mesh(const AssetHandle& meshSource, const std::vector<uint32_t>& submeshes, bool generateColliders)
        : m_MeshSource(meshSource)
          , m_GenerateColliders(generateColliders)
    {
        // Generate a new asset handle
        Handle = {};

        // Make sure to create material table even if meshsource asset cannot be retrieved
        // (this saves having to keep checking mesh->m_Materials is not null elsewhere in the code)
        m_Materials = Ref<MaterialTable>::Create(0);

        if (auto meshSourceAsset = AssetManager::GetAsset<MeshSource>(meshSource); meshSourceAsset)
        {
            SetSubmeshes(submeshes, meshSourceAsset);

            const std::vector<AssetHandle>& meshMaterials = meshSourceAsset->GetMaterials();
            for (size_t i = 0; i < meshMaterials.size(); i++)
                m_Materials->SetMaterial(static_cast<uint32_t>(i), meshMaterials[i]);
        }
    }

    void Mesh::OnDependencyUpdated(AssetHandle handle)
    {
        Library::GetAssetManager()->ReloadDataAsync(Handle);
    }

    void Mesh::SetSubmeshes(const std::vector<uint32_t>& submeshes, Ref<MeshSource> meshSource)
    {
        if (!submeshes.empty())
        {
            m_Submeshes = submeshes;
        }
        else
        {
            const auto& submeshes = meshSource->GetSubmeshes();
            m_Submeshes.resize(submeshes.size());
            for (uint32_t i = 0; i < submeshes.size(); i++)
                m_Submeshes[i] = i;
        }
    }

    ////////////////////////////////////////////////////////
    // StaticMesh //////////////////////////////////////////
    ////////////////////////////////////////////////////////

    StaticMesh::StaticMesh(const AssetHandle& meshSource, bool generateColliders)
        : m_MeshSource(meshSource)
          , m_GenerateColliders(generateColliders)
    {
        // Generate a new asset handle
        Handle = {};

        // Make sure to create material table even if meshsource asset cannot be retrieved
        // (this saves having to keep checking mesh->m_Materials is not null elsewhere in the code)
        m_Materials = Ref<MaterialTable>::Create(0);
        
        if (auto meshSourceAsset = AssetManager::GetAsset<MeshSource>(meshSource); meshSourceAsset)
        {
            SetSubmeshes({}, meshSourceAsset);

            const std::vector<AssetHandle>& meshMaterials = meshSourceAsset->GetMaterials();
            uint32_t numMaterials = static_cast<uint32_t>(meshMaterials.size());
            for (uint32_t i = 0; i < numMaterials; i++)
                m_Materials->SetMaterial(i, meshMaterials[i]);
        }
    }

    StaticMesh::StaticMesh(const AssetHandle& meshSource, const std::vector<uint32_t>& submeshes,
                           bool generateColliders)
        : m_MeshSource(meshSource)
          , m_GenerateColliders(generateColliders)
    {
        // Generate a new asset handle
        Handle = {};

        // Make sure to create material table even if meshsource asset cannot be retrieved
        // (this saves having to keep checking mesh->m_Materials is not null elsewhere in the code)
        m_Materials = Ref<MaterialTable>::Create(0);

        if (auto meshSourceAsset = AssetManager::GetAsset<MeshSource>(meshSource); meshSourceAsset)
        {
            SetSubmeshes(submeshes, meshSourceAsset);

            const std::vector<AssetHandle>& meshMaterials = meshSourceAsset->GetMaterials();
            uint32_t numMaterials = static_cast<uint32_t>(meshMaterials.size());
            for (uint32_t i = 0; i < numMaterials; i++)
                m_Materials->SetMaterial(i, meshMaterials[i]);
        }
    }
    
    void StaticMesh::OnDependencyUpdated(AssetHandle)
    {
        Library::GetAssetManager()->ReloadDataAsync(Handle);
    }

    void StaticMesh::SetSubmeshes(const std::vector<uint32_t>& submeshes, Ref<MeshSource> meshSource)
    {
        if (!submeshes.empty())
        {
            m_Submeshes = submeshes;
        }
        else
        {
            const auto& submeshes = meshSource->GetSubmeshes();
            m_Submeshes.resize(submeshes.size());
            for (uint32_t i = 0; i < submeshes.size(); i++)
                m_Submeshes[i] = i;
        }
    }
}
