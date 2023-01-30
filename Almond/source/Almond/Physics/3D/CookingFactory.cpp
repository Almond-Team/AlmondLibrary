#include "alpch.h"
#include "CookingFactory.h"

#include "PhysicsSystem.h"
#include "PhysXInternal.h"

#include "Almond/Asset/AssetManager.h"
#include "Almond/Library/Library.h"
#include "Almond/Core/Timer.h"

#include <filesystem>

#include "Almond/Utils/FileSystem.h"

namespace Almond
{
	struct CookingData
	{
		physx::PxCooking* CookingSDK;
		physx::PxCookingParams DefaultCookingParameters;

		CookingData(const physx::PxTolerancesScale& scale)
			: CookingSDK(nullptr), DefaultCookingParameters(scale)
		{
		}
	};

	// .hmc file format
	struct AlmondPhysicsMesh
	{
		const char Header[9] = "AlmondMC";
		MeshColliderType Type;
		uint32_t SubmeshCount;
	};

	static CookingData* s_CookingData = nullptr;
	void CookingFactory::Initialize()
	{
		s_CookingData = hnew CookingData(PhysXInternal::GetPhysXSDK().getTolerancesScale());
		s_CookingData->DefaultCookingParameters.midphaseDesc = physx::PxMeshMidPhase::eBVH34;

		s_CookingData->CookingSDK = PxCreateCooking(PX_PHYSICS_VERSION, PhysXInternal::GetFoundation(), s_CookingData->DefaultCookingParameters);
		AL_CORE_ASSERT(s_CookingData->CookingSDK, "Couldn't initialize PhysX Cooking SDK!");
	}

	void CookingFactory::Shutdown()
	{
		s_CookingData->CookingSDK->release();
		s_CookingData->CookingSDK = nullptr;

		delete s_CookingData;
	}

	namespace Utils {

		static std::filesystem::path GetCacheDirectory()
		{
			return Library::GetCacheDirectory() / "Colliders";
		}

		static void CreateCacheDirectoryIfNeeded()
		{
			if (const std::filesystem::path cacheDirectory = GetCacheDirectory(); !std::filesystem::exists(cacheDirectory))
			{
				std::filesystem::create_directories(cacheDirectory);
			}
		}
	}

	std::pair<CookingResult, CookingResult> CookingFactory::CookMesh(AssetHandle colliderHandle, bool invalidateOld)
	{
		return CookMesh(AssetManager::GetAsset<MeshColliderAsset>(colliderHandle), invalidateOld);
	}

	std::pair<CookingResult, CookingResult> CookingFactory::CookMesh(Ref<MeshColliderAsset> colliderAsset, bool invalidateOld /*= false*/)
	{
		AL_SCOPE_TIMER("CookingFactory::CookMesh");

		Utils::CreateCacheDirectoryIfNeeded();

		AssetHandle colliderHandle = colliderAsset->Handle;
		const auto& meshMetadata = AssetManager::GetMetadata(colliderAsset->ColliderMesh);
		if (!meshMetadata.IsValid())
		{
			AL_CORE_ERROR("Invalid mesh");
			return { CookingResult::InvalidMesh, CookingResult::InvalidMesh };
		}

		AL_CORE_ASSERT(meshMetadata.Type == AssetType::StaticMesh || meshMetadata.Type == AssetType::Mesh);
		bool isStaticMesh = meshMetadata.Type == AssetType::StaticMesh;
		Ref<Asset> mesh = AssetManager::GetAsset<Asset>(colliderAsset->ColliderMesh);

		if (!mesh)
		{
			return { CookingResult::InvalidMesh, CookingResult::InvalidMesh };
		}

		// name-handle.hmc
		std::string baseFileName = fmt::format("{0}-{1}", meshMetadata.FilePath.stem().string(), meshMetadata.Handle);

		const bool isPhysicalAsset = !AssetManager::IsMemoryAsset(colliderHandle);

		// NOTE(Peter): Collider Asset is a real asset on disk, so we need to save it's data since it's based on the settings provided by the asset
		if (isPhysicalAsset)
		{
			baseFileName = fmt::format("{0}-{1}", meshMetadata.FilePath.stem().string(), colliderHandle);
		}

		const std::filesystem::path simpleColliderFilePath = Utils::GetCacheDirectory() / fmt::format("{0}-Simple.hmc", baseFileName);

		CachedColliderData colliderData;
		auto simpleMeshResult = CookingResult::Failure;
		auto complexMeshResult = CookingResult::Failure;

		const Ref<MeshSource> meshSource = isStaticMesh ? mesh.As<StaticMesh>()->GetMeshSource() : mesh.As<Mesh>()->GetMeshSource();
		const auto& submeshIndices = isStaticMesh ? mesh.As<StaticMesh>()->GetSubmeshes() : mesh.As<Mesh>()->GetSubmeshes();

		// Cook or load the simple collider
		{
			// NOTE(Peter): We always try and do this because complex colliders can't be triggers
			if (invalidateOld || !std::filesystem::exists(simpleColliderFilePath))
			{
				simpleMeshResult = CookConvexMesh(colliderAsset, meshSource, submeshIndices, colliderData.SimpleColliderData);

				if (simpleMeshResult == CookingResult::Success && !SerializeMeshCollider(simpleColliderFilePath, colliderData.SimpleColliderData))
				{
					AL_CORE_ERROR_TAG("Physics", "Failed to cook simple collider mesh, aborting...");
					simpleMeshResult = CookingResult::Failure;
				}
			}
			else
			{
				colliderData.SimpleColliderData = DeserializeMeshCollider(simpleColliderFilePath);
				simpleMeshResult = CookingResult::Success;
			}

#ifndef AL_DIST
			if (simpleMeshResult == CookingResult::Success)
			{
				GenerateDebugMesh(colliderAsset, colliderData.SimpleColliderData);
			}
#endif
		}

		// Cook or load complex collider mesh
		{
			if (colliderAsset->CollisionComplexity != ECollisionComplexity::UseSimpleAsComplex || simpleMeshResult == CookingResult::Failure)
			{
				const std::filesystem::path complexColliderFilePath = Utils::GetCacheDirectory() / fmt::format("{0}-Complex.hmc", baseFileName);

				if (invalidateOld || !std::filesystem::exists(complexColliderFilePath))
				{
					complexMeshResult = CookTriangleMesh(colliderAsset, meshSource, submeshIndices, colliderData.ComplexColliderData);

					if (complexMeshResult == CookingResult::Success && !SerializeMeshCollider(complexColliderFilePath, colliderData.ComplexColliderData))
					{
						AL_CORE_WARN_TAG("Physics", "Failed to cook complex collider mesh, using simple for everything");
						complexMeshResult = CookingResult::Failure;
					}
				}
				else
				{
					colliderData.ComplexColliderData = DeserializeMeshCollider(complexColliderFilePath);
					complexMeshResult = CookingResult::Success;
				}

				if (complexMeshResult == CookingResult::Success)
				{
#ifndef AL_DIST
					GenerateDebugMesh(colliderAsset, colliderData.ComplexColliderData);
#endif

					if (simpleMeshResult != CookingResult::Success)
					{
						colliderAsset->CollisionComplexity = ECollisionComplexity::UseComplexAsSimple;

						if (isPhysicalAsset)
						{
							AssetImporter::Serialize(colliderAsset);
						}
					}
				}
			}
		}

		if (simpleMeshResult == CookingResult::Success || complexMeshResult == CookingResult::Success)
		{
			// Add to cache
			auto& meshCache = PhysicsSystem::GetMeshCache();
			if (isPhysicalAsset)
			{
				meshCache.m_MeshData[colliderAsset->ColliderMesh][colliderHandle] = colliderData;
			}
			else
			{
				meshCache.m_MeshData[colliderAsset->ColliderMesh][0] = colliderData;
			}
		}

		return { simpleMeshResult, complexMeshResult };
	}

	bool CookingFactory::SerializeMeshCollider(const std::filesystem::path& filepath, MeshColliderData& meshData)
	{
		AlmondPhysicsMesh hmc;
		hmc.Type = meshData.Type;
		hmc.SubmeshCount = static_cast<uint32_t>(meshData.Submeshes.size());

		std::ofstream stream(filepath, std::ios::binary | std::ios::trunc);
		if (!stream)
		{
			stream.close();
			AL_CORE_ERROR("Failed to write collider to {0}", filepath.string());
			for (auto& submesh : meshData.Submeshes)
			{
				submesh.ColliderData.Release();
			}
			meshData.Submeshes.clear();
			return false;
		}

		stream.write(reinterpret_cast<char*>(&hmc), sizeof(AlmondPhysicsMesh));
		for (auto& submesh : meshData.Submeshes)
		{
			stream.write(reinterpret_cast<char*>(glm::value_ptr(submesh.Transform)), sizeof(submesh.Transform));
			stream.write(reinterpret_cast<char*>(&submesh.ColliderData.Size), sizeof(submesh.ColliderData.Size));
			stream.write(static_cast<char*>(submesh.ColliderData.Data), submesh.ColliderData.Size);
		}

		return true;
	}

	MeshColliderData CookingFactory::DeserializeMeshCollider(const std::filesystem::path& filepath)
	{
		// Deserialize
		Buffer colliderBuffer = FileSystem::ReadBytes(filepath);
		const AlmondPhysicsMesh& hmc = *static_cast<AlmondPhysicsMesh*>(colliderBuffer.Data);
		AL_CORE_VERIFY(strcmp(hmc.Header, AlmondPhysicsMesh().Header) == 0);

		auto& meshCache = PhysicsSystem::GetMeshCache();
		MeshColliderData meshData;
		meshData.Type = hmc.Type;
		meshData.Submeshes.resize(hmc.SubmeshCount);

		uint8_t* buffer = colliderBuffer.As<uint8_t>() + sizeof(AlmondPhysicsMesh);
		for (uint32_t i = 0; i < hmc.SubmeshCount; i++)
		{
			SubmeshColliderData& submeshData = meshData.Submeshes[i];

			// Transform
			memcpy(glm::value_ptr(submeshData.Transform), buffer, sizeof(glm::mat4));
			buffer += sizeof(glm::mat4);

			// Data
			const uint32_t size = *reinterpret_cast<uint32_t*>(buffer);
			buffer += sizeof(uint32_t);
			submeshData.ColliderData.Release();
			submeshData.ColliderData = Buffer::Copy(buffer, size);
			buffer += size;
		}

		colliderBuffer.Release();
		return meshData;
	}

	CookingResult CookingFactory::CookConvexMesh(const Ref<MeshColliderAsset>& colliderAsset, const Ref<MeshSource>& meshSource, const std::vector<uint32_t>& submeshIndices, MeshColliderData& outData)
	{
		physx::PxConvexMeshDesc convexDesc;
		convexDesc.flags = physx::PxConvexFlag::eCOMPUTE_CONVEX;

		// Update cooking parameters
		physx::PxCookingParams cookingParams(s_CookingData->DefaultCookingParameters);
		if (colliderAsset->EnableVertexWelding)
		{
			cookingParams.meshPreprocessParams = physx::PxMeshPreprocessingFlag::eWELD_VERTICES;
			cookingParams.meshWeldTolerance = colliderAsset->VertexWeldTolerance;
		}

		if (colliderAsset->CheckZeroAreaTriangles)
		{
			convexDesc.flags |= physx::PxConvexFlag::eCHECK_ZERO_AREA_TRIANGLES;
			cookingParams.areaTestEpsilon = colliderAsset->AreaTestEpsilon;
		}

		if (colliderAsset->ShiftVerticesToOrigin)
		{
			convexDesc.flags |= physx::PxConvexFlag::eSHIFT_VERTICES;
		}

		s_CookingData->CookingSDK->setParams(cookingParams);

		const auto& vertices = meshSource->GetVertices();
		const auto& indices = meshSource->GetIndices();
		const auto& submeshes = meshSource->GetSubmeshes();

		CookingResult cookingResult = CookingResult::Failure;

		for (const auto submeshIndex : submeshIndices)
		{
			const auto& submesh = submeshes[submeshIndex];

			convexDesc.points.count = submesh.VertexCount;
			convexDesc.points.stride = sizeof(Vertex);
			convexDesc.points.data = &vertices[submesh.BaseVertex];
			convexDesc.indices.count = submesh.IndexCount / 3;
			convexDesc.indices.data = &indices[submesh.BaseIndex / 3];
			convexDesc.indices.stride = sizeof(Index);

			if (vertices.size() >= convexDesc.vertexLimit)
			{
				AL_CORE_INFO_TAG("Physics", "Attempting to cook a convex submesh that has more than {0} vertices! Switching to quantizing the input vertices.", convexDesc.vertexLimit);
				convexDesc.flags |= physx::PxConvexFlag::eQUANTIZE_INPUT | physx::PxConvexFlag::eSHIFT_VERTICES;
				convexDesc.quantizedCount = vertices.size(); // TODO: This should be the vertex count for this submesh, not the entire mesh hierarchy
			}
			else
			{
				// Disable input quantization
				convexDesc.flags &= ~physx::PxConvexFlag::eQUANTIZE_INPUT;
			}

			physx::PxDefaultMemoryOutputStream buf;
			physx::PxConvexMeshCookingResult::Enum result;
			if (!s_CookingData->CookingSDK->cookConvexMesh(convexDesc, buf, &result))
			{
				AL_CORE_ERROR("Failed to cook convex mesh {0}", submesh.MeshName);

				for (auto& existingSubmesh : outData.Submeshes)
				{
					existingSubmesh.ColliderData.Release();
				}
				outData.Submeshes.clear();

				cookingResult = PhysXUtils::FromPhysXCookingResult(result);
				break;
			}

			SubmeshColliderData& data = outData.Submeshes.emplace_back();
			data.ColliderData = Buffer::Copy(buf.getData(), buf.getSize());
			data.Transform = submesh.Transform * glm::scale(glm::mat4(1.0f), colliderAsset->ColliderScale);
			cookingResult = CookingResult::Success;
		}

		s_CookingData->CookingSDK->setParams(s_CookingData->DefaultCookingParameters);
		outData.Type = MeshColliderType::Convex;
		return cookingResult;
	}

	CookingResult CookingFactory::CookTriangleMesh(const Ref<MeshColliderAsset>& colliderAsset, const Ref<MeshSource>& meshSource, const std::vector<uint32_t>& submeshIndices, MeshColliderData& outData)
	{
		// Update cooking parameters
		physx::PxCookingParams cookingParams(s_CookingData->DefaultCookingParameters);

		if (colliderAsset->EnableVertexWelding)
		{
			cookingParams.meshPreprocessParams = physx::PxMeshPreprocessingFlag::eWELD_VERTICES;
			cookingParams.meshWeldTolerance = colliderAsset->VertexWeldTolerance;
		}
		s_CookingData->CookingSDK->setParams(cookingParams);

		physx::PxTriangleMeshDesc triangleDesc;
		
		if (colliderAsset->FlipNormals)
		{
			triangleDesc.flags = physx::PxMeshFlag::eFLIPNORMALS;
		}

		CookingResult cookingResult = CookingResult::Failure;

		const auto& vertices = meshSource->GetVertices();
		const auto& indices = meshSource->GetIndices();
		const auto& submeshes = meshSource->GetSubmeshes();

		for (const auto submeshIndex : submeshIndices)
		{
			const auto& submesh = submeshes[submeshIndex];

			triangleDesc.points.stride = sizeof(Vertex);
			triangleDesc.points.count = submesh.VertexCount;
			triangleDesc.points.data = &vertices[submesh.BaseVertex];
			triangleDesc.triangles.stride = sizeof(Index);
			triangleDesc.triangles.count = submesh.IndexCount / 3;
			triangleDesc.triangles.data = &indices[submesh.BaseIndex / 3];

			physx::PxDefaultMemoryOutputStream buf;
			physx::PxTriangleMeshCookingResult::Enum result;
			if (!s_CookingData->CookingSDK->cookTriangleMesh(triangleDesc, buf, &result))
			{
				AL_CORE_ERROR("Failed to cook static mesh {0}", meshSource->GetFilePath());

				for (auto& existingSubmesh : outData.Submeshes)
				{
					existingSubmesh.ColliderData.Release();
				}
				outData.Submeshes.clear();
				cookingResult = PhysXUtils::FromPhysXCookingResult(result);
				break;
			}

			SubmeshColliderData& data = outData.Submeshes.emplace_back();
			data.ColliderData = Buffer::Copy(buf.getData(), buf.getSize());
			data.Transform = submesh.Transform * glm::scale(glm::mat4(1.0f), colliderAsset->ColliderScale);
			cookingResult = CookingResult::Success;
		}

		s_CookingData->CookingSDK->setParams(s_CookingData->DefaultCookingParameters);
		outData.Type = MeshColliderType::Triangle;
		return cookingResult;
	}

#ifndef AL_DIST
	void CookingFactory::GenerateDebugMesh(const Ref<MeshColliderAsset>& colliderAsset, const MeshColliderData& colliderData)
	{
		if (colliderData.Type == MeshColliderType::Triangle && colliderAsset->CollisionComplexity != ECollisionComplexity::UseSimpleAsComplex)
		{
			std::vector<Vertex> vertices;
			std::vector<Index> indices;
			std::vector<Submesh> submeshes;
			for (size_t i = 0; i < colliderData.Submeshes.size(); i++)
			{
				const SubmeshColliderData& submeshData = colliderData.Submeshes[i];

				physx::PxDefaultMemoryInputData input(submeshData.ColliderData.As<physx::PxU8>(), submeshData.ColliderData.Size);
				physx::PxTriangleMesh* trimesh = PhysXInternal::GetPhysXSDK().createTriangleMesh(input);

				if (!trimesh)
				{
					continue;
				}

				const uint32_t nbVerts = trimesh->getNbVertices();
				const physx::PxVec3* triangleVertices = trimesh->getVertices();
				const uint32_t nbTriangles = trimesh->getNbTriangles();
				const auto* tris = static_cast<const physx::PxU16*>(trimesh->getTriangles());

				vertices.reserve(vertices.size() + nbVerts);
				indices.reserve(indices.size() + nbTriangles);

				Submesh& submesh = submeshes.emplace_back();
				submesh.BaseVertex = vertices.size();
				submesh.VertexCount = nbVerts;
				submesh.BaseIndex = indices.size() * 3;
				submesh.IndexCount = nbTriangles * 3;
				submesh.MaterialIndex = 0;
				submesh.Transform = submeshData.Transform;

				for (uint32_t v = 0; v < nbVerts; v++)
				{
					Vertex& v1 = vertices.emplace_back();
					v1.Position = PhysXUtils::FromPhysXVector(triangleVertices[v]);
				}

				for (uint32_t tri = 0; tri < nbTriangles; tri++)
				{
					Index& index = indices.emplace_back();
					index.V1 = tris[3 * tri + 0];
					index.V2 = tris[3 * tri + 1];
					index.V3 = tris[3 * tri + 2];
				}

				trimesh->release();
			}

			if (vertices.size() > 0)
			{
				Ref<MeshSource> meshAsset = Ref<MeshSource>::Create(vertices, indices, submeshes);
				PhysicsSystem::GetMeshCache().AddDebugMesh(colliderAsset, Ref<StaticMesh>::Create(meshAsset));
			}
		}
		else
		{
			std::vector<Vertex> vertices;
			std::vector<Index> indices;
			std::vector<Submesh> submeshes;

			for (size_t i = 0; i < colliderData.Submeshes.size(); i++)
			{
				const SubmeshColliderData& submeshData = colliderData.Submeshes[i];

				physx::PxDefaultMemoryInputData input(submeshData.ColliderData.As<physx::PxU8>(), submeshData.ColliderData.Size);
				physx::PxConvexMesh* convexMesh = PhysXInternal::GetPhysXSDK().createConvexMesh(input);

				if (!convexMesh) continue;

				// Based On: https://github.com/EpicGames/UnrealEngine/blob/release/Engine/Source/ThirdParty/PhysX3/NvCloth/samples/SampleBase/renderer/ConvexRenderMesh.cpp
				const uint32_t nbPolygons = convexMesh->getNbPolygons();
				const physx::PxVec3* convexVertices = convexMesh->getVertices();
				const physx::PxU8* convexIndices = convexMesh->getIndexBuffer();

				uint32_t nbVertices = 0;
				uint32_t nbFaces = 0;
				uint32_t vertCounter = 0;
				uint32_t indexCounter = 0;

				Submesh& submesh = submeshes.emplace_back();
				submesh.BaseVertex = vertices.size();
				submesh.BaseIndex = indices.size() * 3;

				for (uint32_t j = 0; j < nbPolygons; j++)
				{
					physx::PxHullPolygon polygon;
					convexMesh->getPolygonData(j, polygon);
					nbVertices += polygon.mNbVerts;
					nbFaces += (polygon.mNbVerts - 2) * 3;

					uint32_t vI0 = vertCounter;
					for (uint32_t vI = 0; vI < polygon.mNbVerts; vI++)
					{
						Vertex& v = vertices.emplace_back();
						v.Position = PhysXUtils::FromPhysXVector(convexVertices[convexIndices[polygon.mIndexBase + vI]]);
						vertCounter++;
					}

					for (uint32_t vI = 1; vI < static_cast<uint32_t>(polygon.mNbVerts) - 1; vI++)
					{
						Index& index = indices.emplace_back();
						index.V1 = vI0;
						index.V2 = vI0 + vI + 1;
						index.V3 = vI0 + vI;
						indexCounter++;
					}
				}

				submesh.VertexCount = vertCounter;
				submesh.IndexCount = indexCounter * 3;
				submesh.MaterialIndex = 0;
				submesh.Transform = submeshData.Transform;

				convexMesh->release();
			}

			if (vertices.size() > 0)
			{
				Ref<MeshSource> meshAsset = Ref<MeshSource>::Create(vertices, indices, submeshes);
				PhysicsSystem::GetMeshCache().AddDebugMesh(colliderAsset, Ref<Mesh>::Create(meshAsset));
			}
		}

	}
#else
	void CookingFactory::GenerateDebugMesh(AssetHandle collisionMesh) {}
#endif
}
