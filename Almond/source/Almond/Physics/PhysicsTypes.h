#pragma once

#include "Almond/Utils/EnumBitmask.h"

namespace Almond
{
	enum class ECookingResult
	{
		Success,
		ZeroAreaTestFailed,
		PolygonLimitReached,
		LargeTriangle,
		InvalidMesh,
		Failure,
		None
	};

	enum class EForceMode : uint8_t
	{
		Force = 0,
		Impulse,
		VelocityChange,
		Acceleration
	};

	enum class EActorAxis : uint32_t
	{
		None = 0,
		TranslationX = BIT(0), TranslationY = BIT(1), TranslationZ = BIT(2), Translation = TranslationX | TranslationY | TranslationZ,
		RotationX = BIT(3), RotationY = BIT(4), RotationZ = BIT(5), Rotation = RotationX | RotationY | RotationZ,
		ScopedBitmaskMark
	};

	enum class ECollisionDetectionType : uint32_t
	{
		Discrete,
		Continuous
	};

	enum class ECollisionFlags : uint8_t
	{
		None,
		Sides,
		Above,
		Below,
		ScopedBitmaskMark
	};

	enum class EBodyType { Static, Dynamic };

	enum class EFalloffMode { Constant, Linear };
}
