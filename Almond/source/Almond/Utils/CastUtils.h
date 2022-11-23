#pragma once

namespace Almond::Utils
{
	template<typename T>
	void* ToVoidPointerCast(T value)
	{
		void* out = nullptr;
		memcpy(&out, &value, sizeof(T));
		return out;
	}

	template<typename T>
	const void* ToConstVoidPointerCast(T value)
	{
		void* v = nullptr;
		memcpy(&v, &value, sizeof(T));
		const void* out = v;
		return out;
	}
}