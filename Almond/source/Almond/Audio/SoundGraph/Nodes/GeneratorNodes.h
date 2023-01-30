#pragma once

#include "Almond/Audio/SoundGraph/NodeProcessor.h"

#include "Almond/Core/UUID.h"
#include "Almond/Core/FastRandom.h"

#define DECLARE_ID(name) static constexpr Identifier name{ #name }

namespace Almond::SoundGraph
{
	//==============================================================================

	// TODO: make an explicit NodeProcessor for each Noise type to avoid branching
	struct Noise : NodeProcessor
	{
		struct IDs
		{
			DECLARE_ID(Seed);
			DECLARE_ID(NoiseType);

			DECLARE_ID(Value);

		private:
			IDs() = delete;
		};

		explicit Noise(const char* dbgName, UUID id) : NodeProcessor(dbgName, id)
		{
			AddOutStream<float>(IDs::Value, out_Value_Raw);
		}

		NodeProcessor* MakeEmptyCopy() override { return new Noise(dbgName.c_str(), ID); }

		choc::value::ValueView& in_Seed{ AddInStream(IDs::Seed) };
		choc::value::ValueView& in_NoiseType{ AddInStream(IDs::NoiseType) };

		float out_Value_Raw{ 0.0f };

		void Init()
		{
			// TODO: use current time as a seed if not specified by the used and is of default value -1
			
			const auto noiseType = in_NoiseType.get<int32_t>();
			generator.Init(static_cast<int>(in_Seed), static_cast<Generator::EType>(noiseType));
		}

		void Process() final
		{
			// TODO: update seed if changed?

			out_Value_Raw = generator.GetNextValue();
		}

	private:
		struct Generator
		{
		public:
			enum EType : int32_t
			{
				White = 0, Pink = 1, Brownian = 2
			};

		public:
			void Init(int32_t seed, EType noiseType)
			{
				type = noiseType;
				SetSeed(seed);

				if (type == EType::Pink)
				{
					memset(state.pink.bin, 0.0, sizeof(state.pink.bin));
					state.pink.accumulation = 0.0;
					state.pink.counter = 1;
				}

				if (type == EType::Brownian)
				{
					state.brownian.accumulation = 0;
				}
			}

			void SetSeed(int32_t seed) noexcept
			{
				LCG.SetSeed(seed);
			}

			float GetNextValue()
			{
				switch (type)
				{
				case White: return	GetNextValueWhite();
				case Pink: return GetNextValuePink(); 
				case Brownian: return GetNextValueBrownian();
				default: return	GetNextValueWhite();
				}
			}

		private:
			/** Count the number of trailing zero bits */
			static unsigned int Tzcnt32(unsigned int x) noexcept
			{
				/* Special case for odd numbers since they should happen about half the time. */
				if (x & 0x1) return 0;

				if (x == 0) return sizeof(x) << 3;

				unsigned int n = 1;
				if ((x & 0x0000FFFF) == 0) { x >>= 16; n += 16; }
				if ((x & 0x000000FF) == 0) { x >>= 8; n += 8; }
				if ((x & 0x0000000F) == 0) { x >>= 4; n += 4; }
				if ((x & 0x00000003) == 0) { x >>= 2; n += 2; }
				n -= x & 0x00000001;

				return n;
			}

			float GetNextValueWhite() noexcept
			{
				return static_cast<float>(LCG.GetFloat64());
			}

			float GetNextValuePink()
			{
				const uint32_t ibin = Tzcnt32(state.pink.counter) & (PINK_NOISE_BIN_SIZE - 1);

				const double binPrev = state.pink.bin[ibin];
				const double binNext = LCG.GetFloat64();
				state.pink.bin[ibin] = binNext;

				state.pink.accumulation += (binNext - binPrev);
				++state.pink.counter;

				double result = (LCG.GetFloat64() + state.pink.accumulation);
				result /= 10;

				return static_cast<float>(result);
			}

			inline float GetNextValueBrownian()
			{
				double result = (LCG.GetFloat64() + state.brownian.accumulation);
				result /= 1.005; /* Don't escape the -1..1 range on average. */

				state.brownian.accumulation = result;
				result /= 20;

				return static_cast<float>(result);
			}

		private:
			static constexpr auto PINK_NOISE_BIN_SIZE = 16;

			EType type;
			FastRandom LCG;

			union
			{
				struct
				{
					double bin[PINK_NOISE_BIN_SIZE];
					double accumulation;
					uint32_t counter;
				} pink;
				struct
				{
					double accumulation;
				} brownian;
			} state;

		} generator;
	};

	//==============================================================================
	template<typename T>
	struct Random : NodeProcessor
	{
		static_assert(std::is_arithmetic_v<T> && !std::is_same_v<T, bool>, "'Random' can only be of arithmentic type");

		struct IDs // TODO: could replace this with simple enum
		{
			DECLARE_ID(Next);
			DECLARE_ID(Reset);

			DECLARE_ID(Seed);
			DECLARE_ID(Min);
			DECLARE_ID(Max);

			DECLARE_ID(OnNext);
			DECLARE_ID(OnReset);
			DECLARE_ID(Value);

		private:
			IDs() = delete;
		};

		explicit Random(const char* dbgName, UUID id) : NodeProcessor(dbgName, id)
		{
			AddInEvent(IDs::Next, [this](float v) { Next(); });
			AddInEvent(IDs::Reset, [this](float v) { Reset(); });

			AddOutStream(IDs::Value, out_Value_Raw);
		}

		NodeProcessor* MakeEmptyCopy() override { return new Random<T>(dbgName.c_str(), ID); }

		choc::value::ValueView& in_Seed{ AddInStream(IDs::Seed) };
		choc::value::ValueView& in_Min{ AddInStream(IDs::Min) };  // TODO: use template type T
		choc::value::ValueView& in_Max{ AddInStream(IDs::Max) };  // TODO: use template type T

		OutputEvent& out_OnNext{ AddOutEvent(IDs::OnNext) };
		OutputEvent& out_OnReset{ AddOutEvent(IDs::OnReset) };

		T* in_Min_Raw = nullptr;
		T* in_Max_Raw = nullptr;
		int* in_Seed_Raw = nullptr;
		T out_Value_Raw{ 0 };

		void Init() final
		{
			in_Min_Raw = (T*)in_Min.getRawData();
			in_Max_Raw = (T*)in_Max.getRawData();
			in_Seed_Raw = static_cast<int*>(in_Seed.getRawData());

			seed = *in_Seed_Raw;
			if (seed == -1)
			{
				// Set random seed
				random.SetSeed(GetSeedFromCurrentTime()); // TODO: use global random generator to set different seed for every next node
				random.GetInt32();
				seed = random.GetInt32();
			}

			random.SetSeed(seed);
			random.GetInt32();	 //? need to get rid of the initial 0 value the generator produces
		}

		inline void Next()
		{
			out_Value_Raw = random.GetInRange(*in_Min_Raw, *in_Max_Raw);
			out_OnNext << 1.0f;
		}

		inline void Reset()
		{
			out_OnReset << 1.0f;
		}

	private:
		int GetSeedFromCurrentTime() noexcept
		{
			return std::chrono::time_point_cast<std::chrono::microseconds>(std::chrono::system_clock::now()).time_since_epoch().count();
		}

	private:
		FastRandom random;
		int seed = -1;
	};

}

#undef DECLARE_ID
