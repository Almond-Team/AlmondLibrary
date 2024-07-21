#pragma once

namespace Almond
{
	//==============================================================================
	/** Wrapper class for LCG random number generation algorithm
	*/
	struct FastRandom
	{
		FastRandom() = default;
		explicit FastRandom(const int seed) noexcept : State(seed) {}

		void SetSeed(const int newSeed) noexcept { State = newSeed; }
		int GetCurrentSeed() const noexcept { return State; }

		int GetInt32() noexcept
		{
			State = (LCG_A * State + LCG_C) % LCG_M;
			return State;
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

		double GetFloat64InRange(double low, double high) noexcept
		{
			const auto scaleToRangeF64 = [](double x, double low, double high)
			{
				return low + x * (high - low);
			};
			return scaleToRangeF64(GetFloat64(), low, high);
		}

		int GetInt32InRange(int low, int high) noexcept
		{
			if (low >= high)
				return low;

			return low + GetUInt32() / (0xFFFFFFFF / (high - low + 1) + 1);
		}

		float	GetInRange(float low, float high) { return GetFloat32InRange(low, high); }
		double	GetInRange(double low, double high) { return GetFloat64InRange(low, high); }
		int		GetInRange(int low, int high) { return GetInt32InRange(low, high); }

	private:
		int State = DEFAULT_LCG_SEED;

		static constexpr auto DEFAULT_LCG_SEED = 4321;
		static constexpr auto LCG_M = 2147483647;
		static constexpr auto LCG_A = 48271;
		static constexpr auto LCG_C = 0;
	};


	namespace Utils {
		inline int GetSeedFromCurrentTime() noexcept
		{
			int64_t timeSinceEpoch = std::chrono::time_point_cast<std::chrono::microseconds>(std::chrono::system_clock::now()).time_since_epoch().count();

			// NOTE(Yan): Time is used for seed, so 32-bits is fine
			return static_cast<int>(timeSinceEpoch);
		}
	}
}
