#include "alpch.h"
#include "MeshColliderCache.h"

#include "PhysicsSystem.h"

#include "Almond/Asset/AssetManager.h"
#include "Almond/Renderer/MeshFactory.h"

namespace Almond
{
	namespace Utils {

		static std::filesystem::path GetCacheDirectory()
		{
			return Library::GetCacheDirectory() / "Colliders";
		}

		static void CreateCacheDirectoryIfNeeded()
		{
			const std::filesystem::path cacheDirectory = GetCacheDirectory();
			if (!std::filesystem::exists(cacheDirectory))
			{
				std::filesystem::create_directories(cacheDirectory);
			}
		}
	}

	void MeshColliderCache::Init()
	{
		m_BoxMesh = MeshFactory::CreateBox(glm::vec3(1));
		m_SphereMesh = MeshFactory::CreateSphere(0.5f);
		m_CapsuleMesh = MeshFactory::CreateCapsule(0.5f, 1.0f);
	}

	const CachedColliderData& MeshColliderCache::GetMeshData(const Ref<MeshColliderAsset>& colliderAsset)
	{
		const AssetHandle collisionMesh = colliderAsset->ColliderMesh;

		if (m_MeshData.contains(collisionMesh))
		{
			const auto& meshDataMap = m_MeshData.at(collisionMesh);
			if (meshDataMap.contains(colliderAsset->Handle)) return meshDataMap.at(colliderAsset->Handle);

			return meshDataMap.at(0);
		}

		// Create/load collision mesh
	/*	auto[simpleMeshResult, complexMeshResult] = CookingFactory::CookMesh(colliderAsset->Handle);
		AL_CORE_ASSERT(m_MeshData.find(collisionMesh) != m_MeshData.end());*/
		const auto& meshDataMap = m_MeshData.at(collisionMesh);
		AL_CORE_ASSERT(meshDataMap.contains(colliderAsset->Handle));
		return meshDataMap.at(colliderAsset->Handle);
	}

	// Debug meshes get created in CookingFactory::CookMesh
	Ref<Mesh> MeshColliderCache::GetDebugMesh(const Ref<MeshColliderAsset>& colliderAsset)
	{
		const AssetHandle collisionMesh = colliderAsset->ColliderMesh;
		if (m_DebugMeshes.contains(collisionMesh))
		{
			const auto& debugMeshes = m_DebugMeshes.at(collisionMesh);
			
			if (debugMeshes.contains(colliderAsset->Handle)) return debugMeshes.at(colliderAsset->Handle);

			if (!debugMeshes.contains(0)) return nullptr;

			return debugMeshes.at(0);
		}

		return nullptr;
	}

	Ref<StaticMesh> MeshColliderCache::GetDebugStaticMesh(const Ref<MeshColliderAsset>& colliderAsset)
	{
		const AssetHandle collisionMesh = colliderAsset->ColliderMesh;
		
		if (m_DebugStaticMeshes.contains(collisionMesh))
		{
			const auto& debugMeshes = m_DebugStaticMeshes.at(collisionMesh);

			if (debugMeshes.contains(colliderAsset->Handle)) return debugMeshes.at(colliderAsset->Handle);

			if (!debugMeshes.contains(0)) return nullptr;

			return debugMeshes.at(0);
		}

		return nullptr;
	}

	bool MeshColliderCache::Exists(const Ref<MeshColliderAsset>& colliderAsset) const
	{
		const AssetHandle collisionMesh = colliderAsset->ColliderMesh;
		
		if (!m_MeshData.contains(collisionMesh)) return false;

		const auto& meshDataMap = m_MeshData.at(collisionMesh);
		if (AssetManager::IsMemoryAsset(colliderAsset->Handle)) return meshDataMap.contains(0);

		return meshDataMap.contains(colliderAsset->Handle);
	}

	void MeshColliderCache::Rebuild()
	{
		/*AL_CORE_INFO_TAG("Physics", "Rebuilding collider cache");

		if (!FileSystem::DeleteFile(Utils::GetCacheDirectory()))
		{
			AL_CORE_ERROR_TAG("Physics", "Failed to delete collider cache!");
			return;
		}

		Clear();

		const auto& assetRegistry = Project::GetEditorAssetManager()->GetAssetRegistry();
		const auto& memoryAssets = AssetManager::GetMemoryOnlyAssets();

		for (const auto& [filepath, metadata] : assetRegistry)
		{
			if (metadata.Type != AssetType::MeshCollider)
				continue;

			auto [simpleMeshResult, complexMeshResult] = CookingFactory::CookMesh(metadata.Handle, true);

			if (simpleMeshResult != CookingResult::Success)
				AL_CORE_ERROR_TAG("Physics", "Failed to cook simple collider for '{0}'", metadata.Handle);

			if (complexMeshResult != CookingResult::Success)
				AL_CORE_ERROR_TAG("Physics", "Failed to cook complex collider for '{0}'", metadata.Handle);
		}

		for (const auto& [handle, asset] : memoryAssets)
		{
			if (asset->GetAssetType() != AssetType::MeshCollider)
				continue;

			auto[simpleMeshResult, complexMeshResult] = CookingFactory::CookMesh(handle, true);

			if (simpleMeshResult != CookingResult::Success)
				AL_CORE_ERROR_TAG("Physics", "Failed to cook simple collider for '{0}'", handle);

			if (complexMeshResult != CookingResult::Success)
				AL_CORE_ERROR_TAG("Physics", "Failed to cook complex collider for '{0}'", handle);
		}
	
		AL_CORE_INFO_TAG("Physics", "Finished rebuilding collider cache");*/
	}

	void MeshColliderCache::Clear()
	{
		m_MeshData.clear();
		m_DebugStaticMeshes.clear();
		m_DebugMeshes.clear();
	}

	void MeshColliderCache::AddDebugMesh(const Ref<MeshColliderAsset>& colliderAsset, const Ref<StaticMesh>& debugMesh)
	{
		if (AssetManager::IsMemoryAsset(colliderAsset->Handle))
		{
			m_DebugStaticMeshes[colliderAsset->ColliderMesh][0] = debugMesh;
		}
		else
		{
			m_DebugStaticMeshes[colliderAsset->ColliderMesh][colliderAsset->Handle] = debugMesh;
		}
	}

	void MeshColliderCache::AddDebugMesh(const Ref<MeshColliderAsset>& colliderAsset, const Ref<Mesh>& debugMesh)
	{
		if (AssetManager::IsMemoryAsset(colliderAsset->Handle))
		{
			m_DebugMeshes[colliderAsset->ColliderMesh][0] = debugMesh;
		}
		else
		{
			m_DebugMeshes[colliderAsset->ColliderMesh][colliderAsset->Handle] = debugMesh;
		}
	}
}

