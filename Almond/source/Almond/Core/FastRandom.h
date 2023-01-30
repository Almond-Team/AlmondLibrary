#pragma once

namespace Almond
{
	//==============================================================================
	/** Wrapper class for LCG random number generation algorithm
	*/
	struct FastRandom
	{
		FastRandom() = default;
		FastRandom(const int seed) noexcept : m_State(seed) {}

		void SetSeed(const int newSeed) noexcept { m_State = newSeed; }
		[[nodiscard]] int GetCurrentSeed() const noexcept { return m_State; }

		int GetInt32() noexcept
		{
			m_State = (LCG_A * m_State + LCG_C) % LCG_M;
			return m_State;
		}

		unsigned int	GetUInt32() noexcept { return static_cast<unsigned int>(GetInt32()); }
		short			GetInt16() noexcept { return static_cast<short>(GetInt32() & 0xFFFF); }
		unsigned short	GetUInt16() noexcept { return static_cast<unsigned short>(GetInt16() & 0xFFFF); }
		double			GetFloat64() noexcept { return GetInt32() / static_cast<double>(0x7FFFFFFF); }
		float			GetFloat32() noexcept { return static_cast<float>(GetFloat64()); }

		float GetFloat32InRange(const float low, const float high) noexcept
		{
			const auto scaleToRangeF32 = [](const float x, const float low, const float high)
			{
				return low + x * (high - low);
			};
			return scaleToRangeF32(GetFloat32(), low, high);
		}

		double GetFloat64InRange(const double low, const double high) noexcept
		{
			const auto scaleToRangeF64 = [](const double x, const double low, const double high)
			{
				return low + x * (high - low);
			};
			return scaleToRangeF64(GetFloat64(), low, high);
		}

		int GetInt32InRange(const int low, const int high) noexcept
		{
			if (low >= high)
				return low;

			return static_cast<int>(low + GetUInt32() / (0xFFFFFFFF / (high - low + 1) + 1));
		}

		float	GetInRange(const float low, const float high) { return GetFloat32InRange(low, high); }
		double	GetInRange(const double low, const double high) { return GetFloat64InRange(low, high); }
		int		GetInRange(const int low, const int high) { return GetInt32InRange(low, high); }

	private:
		int m_State = DEFAULT_LCG_SEED;

		static constexpr auto DEFAULT_LCG_SEED = 4321;
		static constexpr auto LCG_M = 2147483647;
		static constexpr auto LCG_A = 48271;
		static constexpr auto LCG_C = 0;
	};
}
