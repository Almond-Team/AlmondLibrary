#pragma once

#include "Almond/Audio/SoundGraph/NodeProcessor.h"
#include "Almond/Core/UUID.h"

#define DECLARE_ID(name) static constexpr Identifier name{ #name }

namespace Almond::SoundGraph
{
	//==========================================================================
	struct AddFloats : NodeProcessor
	{
		struct IDs
		{
			DECLARE_ID(Value1);
			DECLARE_ID(Value2);
			DECLARE_ID(Out);
		};
		explicit AddFloats(const char* dbgName, UUID id) : NodeProcessor(dbgName, id)
		{
		}

		NodeProcessor* MakeEmptyCopy() override { return new AddFloats(dbgName.c_str(), ID); }

		void Init() final
		{
			in_Value1_Raw = static_cast<float*>(in_Value1.getRawData());
			in_Value2_Raw = static_cast<float*>(in_Value2.getRawData());
		}

		choc::value::ValueView& in_Value1{ AddInStream(IDs::Value1) };
		choc::value::ValueView& in_Value2{ AddInStream(IDs::Value2) };

		choc::value::ValueView& out_Out{ AddOutStream<float>(IDs::Out, out_Value_Raw) };

		float* in_Value1_Raw = nullptr; //? this indirection is still not ideal
		float* in_Value2_Raw = nullptr;
		float out_Value_Raw{ 0.0f };

		virtual void Process() final
		{
			out_Value_Raw = (*in_Value1_Raw) + (*in_Value2_Raw);
		}
	};

	//==========================================================================
	struct MultFloats : NodeProcessor
	{
		struct IDs
		{
			DECLARE_ID(Value);
			DECLARE_ID(Multiplier);
			DECLARE_ID(Out);
		};
		explicit MultFloats(const char* dbgName, UUID id) : NodeProcessor(dbgName, id)
		{
		}

		NodeProcessor* MakeEmptyCopy() override { return new MultFloats(dbgName.c_str(), ID); }

		void Init() final
		{
			in_Value_Raw = static_cast<float*>(in_Value.getRawData());
			in_Multiplier_Raw = static_cast<float*>(in_Multiplier.getRawData());
		}

		choc::value::ValueView& in_Value{ AddInStream(IDs::Value) };
		choc::value::ValueView& in_Multiplier{ AddInStream(IDs::Multiplier) };

		choc::value::ValueView& out_Out{ AddOutStream<float>(IDs::Out, out_Value_Raw) };

		float* in_Value_Raw = nullptr;
		float* in_Multiplier_Raw = nullptr;
		float out_Value_Raw{ 0.0f };

		virtual void Process() final
		{
			out_Value_Raw = (*in_Value_Raw) * (*in_Multiplier_Raw);
		}
	};

}

#undef DECLARE_ID
