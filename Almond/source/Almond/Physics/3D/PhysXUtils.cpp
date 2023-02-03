#include "alpch.h"
#include "PhysXUtils.h"

#include "Almond/Math/Math.h"

namespace Almond::PhysXUtils
{
	physx::PxTransform ToPhysXTransform(const TransformComponent& transform)
	{
		const physx::PxQuat r = ToPhysXQuat(glm::quat(transform.Rotation));
		const physx::PxVec3 p = ToPhysXVector(transform.Translation);
		return {p, r};
	}

	physx::PxTransform ToPhysXTransform(const glm::mat4& transform)
	{
		glm::vec3 translation, rotation, scale;
		Math::DecomposeTransform(transform, translation, rotation, scale);

		const physx::PxQuat r = ToPhysXQuat(glm::quat(rotation));
		const physx::PxVec3 p = ToPhysXVector(translation);
		return {p, r};
	}

	physx::PxTransform ToPhysXTransform(const glm::vec3& translation, const glm::vec3& rotation)
	{
		return {ToPhysXVector(translation), ToPhysXQuat(glm::quat(rotation))};
	}

	physx::PxMat44 ToPhysXMatrix(const glm::mat4& matrix)
	{
		// return *(physx::PxMat44*)&matrix;
		physx::PxMat44 out;

		out.column0.x = matrix[0][0];
		out.column0.y = matrix[0][1];
		out.column0.z = matrix[0][2];
		out.column0.w = matrix[0][3];

		out.column1.x = matrix[1][0];
		out.column1.y = matrix[1][1];
		out.column1.z = matrix[1][2];
		out.column1.w = matrix[1][3];

		out.column2.x = matrix[2][0];
		out.column2.y = matrix[2][1];
		out.column2.z = matrix[2][2];
		out.column2.w = matrix[2][3];

		out.column3.x = matrix[3][0];
		out.column3.y = matrix[3][1];
		out.column3.z = matrix[3][2];
		out.column3.w = matrix[3][3];

		return out;
	}
	
	const physx::PxVec3& ToPhysXVector(const glm::vec3& vector)
	{
		// return *(physx::PxVec3*)&vector;
		const auto out = new physx::PxVec3;

		out->x = vector[0];
		out->y = vector[1];
		out->z = vector[2];

		return *out;
	}
	
	const physx::PxVec4& ToPhysXVector(const glm::vec4& vector)
	{
		// return *(physx::PxVec4*)&vector;
		const auto out = new physx::PxVec4;

		out->x = vector[0];
		out->y = vector[1];
		out->z = vector[2];
		out->w = vector[3];

		return *out;
	}
	physx::PxExtendedVec3 ToPhysXExtendedVector(const glm::vec3& vector)
	{
		return {static_cast<double>(vector.x), static_cast<double>(vector.y), static_cast<double>(vector.z)};
	}
	
	physx::PxQuat ToPhysXQuat(const glm::quat& quat)
	{
		return {quat.x, quat.y, quat.z, quat.w};
	}

	glm::mat4 FromPhysXTransform(const physx::PxTransform& transform)
	{
		const glm::quat rotation = FromPhysXQuat(transform.q);
		const glm::vec3 position = FromPhysXVector(transform.p);
		return glm::translate(glm::mat4(1.0F), position) * glm::toMat4(rotation);
	}

	glm::mat4 FromPhysXMatrix(const physx::PxMat44& matrix)
	{
		// return *(glm::mat4*)&matrix;
		glm::mat4 out;

		out[0][0] = matrix.column0.x;
		out[0][1] = matrix.column0.y;
		out[0][2] = matrix.column0.z;
		out[0][3] = matrix.column0.w;

		out[1][0] = matrix.column1.x;
		out[1][1] = matrix.column1.y;
		out[1][2] = matrix.column1.z;
		out[1][3] = matrix.column1.w;

		out[2][0] = matrix.column2.x;
		out[2][1] = matrix.column2.y;
		out[2][2] = matrix.column2.z;
		out[2][3] = matrix.column2.w;

		out[3][0] = matrix.column3.x;
		out[3][1] = matrix.column3.y;
		out[3][2] = matrix.column3.z;
		out[3][3] = matrix.column3.w;

		return out;
	}
	
	glm::vec3 FromPhysXVector(const physx::PxVec3& vector)
	{
		// return *(glm::vec3*)&vector;
		glm::vec3 out;

		out.x = vector.x;
		out.y = vector.y;
		out.z = vector.z;

		return out;
	}
	
	glm::vec4 FromPhysXVector(const physx::PxVec4& vector)
	{
		// return *(glm::vec4*)&vector;

		glm::vec4 out;

		out.x = vector.x;
		out.y = vector.y;
		out.z = vector.z;
		out.w = vector.w;

		return out;
	}
	
	glm::quat FromPhysXQuat(const physx::PxQuat& quat)
	{
		// return *(glm::quat*)&quat;
		return {quat.w, quat.x, quat.y, quat.z};
	}

	CookingResult FromPhysXCookingResult(physx::PxConvexMeshCookingResult::Enum cookingResult)
	{
		switch (cookingResult)
		{
			case physx::PxConvexMeshCookingResult::eSUCCESS:				return CookingResult::Success;
			case physx::PxConvexMeshCookingResult::eZERO_AREA_TEST_FAILED:	return CookingResult::ZeroAreaTestFailed;
			case physx::PxConvexMeshCookingResult::ePOLYGONS_LIMIT_REACHED: return CookingResult::PolygonLimitReached;
			case physx::PxConvexMeshCookingResult::eFAILURE:				return CookingResult::Failure;
		}

		return CookingResult::Failure;
	}

	CookingResult FromPhysXCookingResult(physx::PxTriangleMeshCookingResult::Enum cookingResult)
	{
		switch (cookingResult)
		{
			case physx::PxTriangleMeshCookingResult::eSUCCESS:			return CookingResult::Success;
			case physx::PxTriangleMeshCookingResult::eLARGE_TRIANGLE:	return CookingResult::LargeTriangle;
			case physx::PxTriangleMeshCookingResult::eFAILURE:			return CookingResult::Failure;
		}

		return CookingResult::Failure;
	}

	const char* CookingResultToString(CookingResult cookingResult)
	{
		switch (cookingResult)
		{
			case CookingResult::Success:				return "Success";
			case CookingResult::ZeroAreaTestFailed:		return "ZeroAreTestFailed";
			case CookingResult::PolygonLimitReached:	return "PolygonLimitReached";
			case CookingResult::LargeTriangle:			return "LargeTriangle";
			case CookingResult::InvalidMesh:			return "InvalidMesh";
			case CookingResult::Failure:				return "Failure";
		}

		AL_CORE_ASSERT(false);
		return "";
	}

<<<<<<< HEAD
	physx::PxBroadPhaseType::Enum AlmondToPhysXBroadphaseType(BroadphaseType type)
=======
	physx::PxBroadPhaseType::Enum HazelToPhysXBroadphaseType(BroadphaseType type)
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	{
		switch (type)
		{
			case BroadphaseType::SweepAndPrune:		return physx::PxBroadPhaseType::eSAP;
			case BroadphaseType::MultiBoxPrune:		return physx::PxBroadPhaseType::eMBP;
			case BroadphaseType::AutomaticBoxPrune: return physx::PxBroadPhaseType::eABP;
		}

		return physx::PxBroadPhaseType::eABP;
	}

<<<<<<< HEAD
	physx::PxFrictionType::Enum AlmondToPhysXFrictionType(FrictionType type)
=======
	physx::PxFrictionType::Enum HazelToPhysXFrictionType(FrictionType type)
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	{
		switch (type)
		{
			case FrictionType::Patch:			return physx::PxFrictionType::ePATCH;
			case FrictionType::OneDirectional:	return physx::PxFrictionType::eONE_DIRECTIONAL;
			case FrictionType::TwoDirectional:	return physx::PxFrictionType::eTWO_DIRECTIONAL;
		}

		return physx::PxFrictionType::ePATCH;
	}

    physx::PxFilterData BuildFilterData(const PhysicsLayer& layerInfo, CollisionDetectionType collisionDetection)
    {
		physx::PxFilterData filterData;
		filterData.word0 = layerInfo.BitValue;
		filterData.word1 = layerInfo.CollidesWith;
		filterData.word2 = static_cast<uint32_t>(collisionDetection);
		filterData.word3 = layerInfo.LayerID;

		return filterData;
    }

    const char* PhysXGeometryTypeToString(physx::PxGeometryType::Enum geometryType)
    {
		switch (geometryType)
		{
			case physx::PxGeometryType::eSPHERE:		return "Sphere";
			case physx::PxGeometryType::ePLANE:			return "Plane";
			case physx::PxGeometryType::eCAPSULE:		return "Capsule";
			case physx::PxGeometryType::eBOX:			return "Box";
			case physx::PxGeometryType::eCONVEXMESH:	return "Convex Mesh";
			case physx::PxGeometryType::eTRIANGLEMESH:	return "Triangle Mesh";
			case physx::PxGeometryType::eHEIGHTFIELD:	return "Height Field";
		}

		AL_CORE_VERIFY(false);
		return "Invalid";
    }

}
