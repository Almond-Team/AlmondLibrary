#pragma once

#include "Almond/Core/Logger/Assert.h"

#include <cstdint>

namespace Meta
{
	enum class Wrapper : uint8_t
	{
		PRIMITIVE = 1,
		ARRAY,
		STRING,
		OBJECT
	};

	enum class Type : uint8_t
	{
		I8 = 1,
		I16,
		I32,
		I64,

		FLOAT,
		DOUBLE,

		BOOL
	};

	template<typename ...>
	uint8_t GetTypeSize(Type type)
	{
		switch (type)
		{
			case Type::BOOL:	return sizeof(bool);

			case Type::I8:		return sizeof(uint8_t);
			case Type::I16:		return sizeof(int16_t);
			case Type::I32:		return sizeof(int32_t);
			case Type::I64:		return sizeof(int64_t);

			case Type::FLOAT:	return sizeof(float);
			case Type::DOUBLE:	return sizeof(double);
		}

		AL_CORE_ASSERT(false, "Unknown type")
		return 0;
	}
}
