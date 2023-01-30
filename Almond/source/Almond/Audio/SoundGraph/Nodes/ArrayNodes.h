#pragma once

#include "Almond/Audio/SoundGraph/NodeProcessor.h"

#include "Almond/Core/FastRandom.h"

#include <chrono>

#define DECLARE_ID(name) static constexpr Identifier name{ #name }

namespace Almond::SoundGraph
{
	//==============================================================================
	/** Get random item from Array.
	*/
	template<typename T>
	struct RandomGet : NodeProcessor
	{
		struct IDs // TODO: could replace this with simple enum
		{
			DECLARE_ID(Next);
			DECLARE_ID(Reset);

			DECLARE_ID(InArray);
			DECLARE_ID(Seed);
			DECLARE_ID(NoRepeats);
			DECLARE_ID(EnabledSharedState);

			DECLARE_ID(OnNext);
			DECLARE_ID(OnReset);
			DECLARE_ID(Element);

		private:
			IDs() = delete;
		};

		explicit RandomGet(const char* dbgName, UUID id) : NodeProcessor(dbgName, id)
		{
			AddInEvent(IDs::Next, [this](float v) { Next(); });
			AddInEvent(IDs::Reset, [this](float v) { Reset(); });

			//AddInStream(IDs::NoRepeats); // TODO
			//AddInStream(IDs::EnabledSharedState); // TODO

			AddOutStream<T>(IDs::Element, out_Element_Raw);
		}

		NodeProcessor* MakeEmptyCopy() override { return new RandomGet<T>(dbgName.c_str(), ID); }

		choc::value::ValueView& in_Array{ AddInStream(IDs::InArray) }; // TODO: use template type T ?
		choc::value::ValueView& in_Seed{ AddInStream(IDs::Seed) };
		int* in_Seed_Raw = nullptr;

		OutputEvent& out_OnNext{ AddOutEvent(IDs::OnNext) };
		OutputEvent& out_OnReset{ AddOutEvent(IDs::OnReset) };

		T out_Element_Raw{ 0 };

		void Init() final
		{
			in_Seed_Raw = static_cast<int*>(in_Seed.getRawData());

			arraySize = in_Array.size();

			// If seed is at default value -1, take current time as a seed

			seed = *in_Seed_Raw;
			if (seed == -1)
			{
				seed = GetSeedFromCurrentTime();
			}

			random.SetSeed(seed);
			random.GetInt32(); //? need to get rid of the initial 0 value the generator produces
		}

		void Next()
		{
			// If input Array has changed, we need to recreate uniform_int_distribution with new range
			arraySize = in_Array.size();

			const auto index = random.GetInt32InRange(0, arraySize - 1);
			out_Element_Raw = ((T*)in_Array.getRawData())[index];
			out_OnNext << 1.0f;
		}

		inline void Reset()
		{
			seed = GetSeedFromCurrentTime();
			random.SetSeed(seed);
			out_OnReset << 1.0f;
		}

	private:
		int GetSeedFromCurrentTime() const noexcept
		{
			return std::chrono::time_point_cast<std::chrono::microseconds>(std::chrono::system_clock::now()).time_since_epoch().count();
		}

	private:
		size_t arraySize = 0;
		int seed = -1;

		FastRandom random;
	};

	//==============================================================================
	/** Get item from Array.
	*/
	template<typename T>
	struct Get : NodeProcessor
	{
		struct IDs // TODO: could replace this with simple enum
		{
			DECLARE_ID(Trigger);

			DECLARE_ID(InArray);
			DECLARE_ID(Index);

			DECLARE_ID(OnTrigger);
			DECLARE_ID(Element);

		private:
			IDs() = delete;
		};

		explicit Get(const char* dbgName, UUID id) : NodeProcessor(dbgName, id)
		{
			AddInEvent(IDs::Trigger, [this](const float v) { Trigger(v); });

			AddOutStream<T>(IDs::Element, out_Element_Raw);
		}

		NodeProcessor* MakeEmptyCopy() override { return new Get<T>(dbgName.c_str(), ID); }

		choc::value::ValueView& in_Array{ AddInStream(IDs::InArray) };
		choc::value::ValueView& in_Index{ AddInStream(IDs::Index) }; // TODO: if index is negative, take that number from the end of the array

		OutputEvent& out_OnTrigger{ AddOutEvent(IDs::OnTrigger) };

		T out_Element_Raw{ 0 };

		void Trigger(float v)
		{
			const auto arraySize = in_Array.size();
			const auto index = static_cast<int>(in_Index);
			AL_CORE_ASSERT(index >= 0 && index < arraySize);

			const auto& element = ((T*)in_Array.getRawData())[(index >= arraySize) ? (index % arraySize) : index];
			out_Element_Raw = element;
			out_OnTrigger << element; // TODO: value typed events? This seems to be redundand to send to Out Value and trigger Out Event
		}
	};

}

#undef DECLARE_ID
