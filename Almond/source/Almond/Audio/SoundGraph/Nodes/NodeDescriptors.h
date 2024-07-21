#pragma once

#include "Almond/Audio/SoundGraph/NodeProcessor.h"

#include "NodeTypes.h"
#include "Almond/Reflection/TypeDescriptor.h"

// Sometimes we need to reuse NodeProcessor types for different nodes,
// so that they have different names and other editor UI properties
// but the same NodeProcessor type in the backend.
// In such case we declare alias ID here and define it in the SoundGraphNodes.cpp,
// adding and extra entry to the registry of the same NodeProcessor type,
// but with a differen name.
// Actual NodeProcessor type for the alias is assigned in SoundgGraphFactory.cpp
//! Name aliases must already be "User Friendly Type Name" in format: "Get Random (Float)" instead of "GetRandom<float>"
namespace Almond::SoundGraph::NameAliases
{
    static constexpr auto AddAudio = "Add (Audio)"
                          , AddFloatAudio = "Add (Float to Audio)"
                          , MultAudioFloat = "Multiply (Audio by Float)"
                          , MultAudio = "Multiply (Audio)"
                          , SubtractAudio = "Subtract (Audio)"
                          , MinAudio = "Min (Audio)"
                          , MaxAudio = "Max (Audio)"
                          , ClampAudio = "Clamp (Audio)"
                          , MapRangeAudio = "Map Range (Audio)"
                          , GetWave = "Get (Wave)"
                          , GetRandomWave = "Get Random (Wave)"
                          , ADEnvelope = "AD Envelope"
                          , BPMToSeconds = "BPM to Seconds";

#undef NAME_ALIAS
}


// TODO: somehow add value overrides here?
//		Alternativelly I could create a function that takes NodeProcessor type and returns only named overrides and verifies member names

namespace Almond::SoundGraph
{
    struct TagInputs
    {
    };

    struct TagOutputs
    {
    };

    template <typename T>
    struct NodeDescription;

    template <typename T>
    using DescribedNode = Type::is_specialized<NodeDescription<std::remove_cvref_t<T>>>;
}

//! Example
#if 0
	DESCRIBED_TAGGED(Almond::SoundGraph::Add<float>, Almond::Nodes::TagInputs,
		&Almond::SoundGraph::Add<float>::in_Value1,
		&Almond::SoundGraph::Add<float>::in_Value2);

	DESCRIBED_TAGGED(Almond::SoundGraph::Add<float>, Almond::Nodes::TagOutputs,
		&Almond::SoundGraph::Add<float>::out_Out);

	template<> struct Almond::Nodes::NodeDescription<Almond::SoundGraph::Add<float>>
	{
		using Inputs = Almond::Type::Description<Almond::SoundGraph::Add<float>, Almond::Nodes::TagInputs>;
		using Outputs = Almond::Type::Description<Almond::SoundGraph::Add<float>, Almond::Nodes::TagOutputs>;
	};
#endif

#ifndef NODE_INPUTS
#define NODE_INPUTS(...) __VA_ARGS__
#endif // !NODE_INPUTS

#ifndef NODE_OUTPUTS
#define NODE_OUTPUTS(...) __VA_ARGS__
#endif // !NODE_OUTPUTS

// TODO: type and name overrides
// TODO: node with no inputs / outputs
#ifndef DESCRIBE_NODE
#define DESCRIBE_NODE(NodeType, InputList, OutputList)									\
	DESCRIBED_TAGGED(NodeType, Almond::SoundGraph::TagInputs, InputList)						\
	DESCRIBED_TAGGED(NodeType, Almond::SoundGraph::TagOutputs, OutputList)					\
																							\
	template<> struct Almond::SoundGraph::NodeDescription<NodeType>							\
	{																						\
		using Inputs = Almond::Type::Description<NodeType, Almond::SoundGraph::TagInputs>;	\
		using Outputs = Almond::Type::Description<NodeType, Almond::SoundGraph::TagOutputs>;	\
	};
#endif // !DESCRIBE_NODE

DESCRIBE_NODE(Almond::SoundGraph::Add<float>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Add<float>::in_Value1,
                  &Almond::SoundGraph::Add<float>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Add<float>::out_Out)
);

DESCRIBE_NODE(Almond::SoundGraph::Add<int>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Add<int>::in_Value1,
                  &Almond::SoundGraph::Add<int>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Add<int>::out_Out)
);

DESCRIBE_NODE(Almond::SoundGraph::Subtract<float>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Subtract<float>::in_Value1,
                  &Almond::SoundGraph::Subtract<float>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Subtract<float>::out_Out)
);

DESCRIBE_NODE(Almond::SoundGraph::Subtract<int>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Subtract<int>::in_Value1,
                  &Almond::SoundGraph::Subtract<int>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Subtract<int>::out_Out)
);

DESCRIBE_NODE(Almond::SoundGraph::Multiply<float>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Multiply<float>::in_Value,
                  &Almond::SoundGraph::Multiply<float>::in_Multiplier),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Multiply<float>::out_Out)
);

DESCRIBE_NODE(Almond::SoundGraph::Multiply<int>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Multiply<int>::in_Value,
                  &Almond::SoundGraph::Multiply<int>::in_Multiplier),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Multiply<int>::out_Out)
);

DESCRIBE_NODE(Almond::SoundGraph::Divide<float>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Divide<float>::in_Value,
                  &Almond::SoundGraph::Divide<float>::in_Denominator),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Divide<float>::out_Out)
);

DESCRIBE_NODE(Almond::SoundGraph::Divide<int>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Divide<int>::in_Value,
                  &Almond::SoundGraph::Divide<int>::in_Denominator),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Divide<int>::out_Out)
);

DESCRIBE_NODE(Almond::SoundGraph::Power,
              NODE_INPUTS(
                  &Almond::SoundGraph::Power::in_Base,
                  &Almond::SoundGraph::Power::in_Exponent),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Power::out_Out)
);

DESCRIBE_NODE(Almond::SoundGraph::Log,
              NODE_INPUTS(
                  &Almond::SoundGraph::Log::in_Base,
                  &Almond::SoundGraph::Log::in_Value),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Log::out_Out)
);

DESCRIBE_NODE(Almond::SoundGraph::LinearToLogFrequency,
              NODE_INPUTS(
                  &Almond::SoundGraph::LinearToLogFrequency::in_Value,
                  &Almond::SoundGraph::LinearToLogFrequency::in_Min,
                  &Almond::SoundGraph::LinearToLogFrequency::in_Max,
                  &Almond::SoundGraph::LinearToLogFrequency::in_MinFrequency,
                  &Almond::SoundGraph::LinearToLogFrequency::in_MaxFrequency),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::LinearToLogFrequency::out_Frequency)
);

DESCRIBE_NODE(Almond::SoundGraph::FrequencyLogToLinear,
              NODE_INPUTS(
                  &Almond::SoundGraph::FrequencyLogToLinear::in_Frequency,
                  &Almond::SoundGraph::FrequencyLogToLinear::in_MinFrequency,
                  &Almond::SoundGraph::FrequencyLogToLinear::in_MaxFrequency,
                  &Almond::SoundGraph::FrequencyLogToLinear::in_Min,
                  &Almond::SoundGraph::FrequencyLogToLinear::in_Max),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::FrequencyLogToLinear::out_Value)
);

DESCRIBE_NODE(Almond::SoundGraph::Modulo,
              NODE_INPUTS(
                  &Almond::SoundGraph::Modulo::in_Value,
                  &Almond::SoundGraph::Modulo::in_Modulo),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Modulo::out_Out)
);

DESCRIBE_NODE(Almond::SoundGraph::Min<float>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Min<float>::in_A,
                  &Almond::SoundGraph::Min<float>::in_B),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Min<float>::out_Value)
);

DESCRIBE_NODE(Almond::SoundGraph::Min<int>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Min<int>::in_A,
                  &Almond::SoundGraph::Min<int>::in_B),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Min<int>::out_Value)
);

DESCRIBE_NODE(Almond::SoundGraph::Max<float>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Max<float>::in_A,
                  &Almond::SoundGraph::Max<float>::in_B),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Max<float>::out_Value)
);

DESCRIBE_NODE(Almond::SoundGraph::Max<int>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Max<int>::in_A,
                  &Almond::SoundGraph::Max<int>::in_B),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Max<int>::out_Value)
);

DESCRIBE_NODE(Almond::SoundGraph::Clamp<float>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Clamp<float>::in_In,
                  &Almond::SoundGraph::Clamp<float>::in_Min,
                  &Almond::SoundGraph::Clamp<float>::in_Max),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Clamp<float>::out_Value)
);

DESCRIBE_NODE(Almond::SoundGraph::Clamp<int>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Clamp<int>::in_In,
                  &Almond::SoundGraph::Clamp<int>::in_Min,
                  &Almond::SoundGraph::Clamp<int>::in_Max),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Clamp<int>::out_Value)
);

DESCRIBE_NODE(Almond::SoundGraph::MapRange<float>,
              NODE_INPUTS(
                  &Almond::SoundGraph::MapRange<float>::in_In,
                  &Almond::SoundGraph::MapRange<float>::in_InRangeA,
                  &Almond::SoundGraph::MapRange<float>::in_InRangeB,
                  &Almond::SoundGraph::MapRange<float>::in_OutRangeA,
                  &Almond::SoundGraph::MapRange<float>::in_OutRangeB,
                  &Almond::SoundGraph::MapRange<float>::in_Clamped),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::MapRange<float>::out_Value)
);

DESCRIBE_NODE(Almond::SoundGraph::MapRange<int>,
              NODE_INPUTS(
                  &Almond::SoundGraph::MapRange<int>::in_In,
                  &Almond::SoundGraph::MapRange<int>::in_InRangeA,
                  &Almond::SoundGraph::MapRange<int>::in_InRangeB,
                  &Almond::SoundGraph::MapRange<int>::in_OutRangeA,
                  &Almond::SoundGraph::MapRange<int>::in_OutRangeB,
                  &Almond::SoundGraph::MapRange<int>::in_Clamped),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::MapRange<int>::out_Value)
);

DESCRIBE_NODE(Almond::SoundGraph::WavePlayer,
              NODE_INPUTS(
                  &Almond::SoundGraph::WavePlayer::Play,
                  &Almond::SoundGraph::WavePlayer::Stop,
                  &Almond::SoundGraph::WavePlayer::in_WaveAsset,
                  &Almond::SoundGraph::WavePlayer::in_StartTime,
                  &Almond::SoundGraph::WavePlayer::in_Loop,
                  &Almond::SoundGraph::WavePlayer::in_NumberOfLoops),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::WavePlayer::out_OnPlay,
                  &Almond::SoundGraph::WavePlayer::out_OnFinish,
                  &Almond::SoundGraph::WavePlayer::out_OnLooped,
                  &Almond::SoundGraph::WavePlayer::out_PlaybackPosition,
                  &Almond::SoundGraph::WavePlayer::out_OutLeft,
                  &Almond::SoundGraph::WavePlayer::out_OutRight)
);

DESCRIBE_NODE(Almond::SoundGraph::Get<float>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Get<float>::Trigger,
                  &Almond::SoundGraph::Get<float>::in_Array,
                  &Almond::SoundGraph::Get<float>::in_Index),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Get<float>::out_OnTrigger,
                  &Almond::SoundGraph::Get<float>::out_Element)
);

DESCRIBE_NODE(Almond::SoundGraph::Get<int>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Get<int>::Trigger,
                  &Almond::SoundGraph::Get<int>::in_Array,
                  &Almond::SoundGraph::Get<int>::in_Index),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Get<int>::out_OnTrigger,
                  &Almond::SoundGraph::Get<int>::out_Element)
);

DESCRIBE_NODE(Almond::SoundGraph::Get<int64_t>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Get<int64_t>::Trigger,
                  &Almond::SoundGraph::Get<int64_t>::in_Array,
                  &Almond::SoundGraph::Get<int64_t>::in_Index),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Get<int64_t>::out_OnTrigger,
                  &Almond::SoundGraph::Get<int64_t>::out_Element)
);

DESCRIBE_NODE(Almond::SoundGraph::GetRandom<float>,
              NODE_INPUTS(
                  &Almond::SoundGraph::GetRandom<float>::Next,
                  &Almond::SoundGraph::GetRandom<float>::Reset,
                  &Almond::SoundGraph::GetRandom<float>::in_Array,
                  &Almond::SoundGraph::GetRandom<float>::in_Seed),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::GetRandom<float>::out_OnNext,
                  &Almond::SoundGraph::GetRandom<float>::out_OnReset,
                  &Almond::SoundGraph::GetRandom<float>::out_Element)
);

DESCRIBE_NODE(Almond::SoundGraph::GetRandom<int>,
              NODE_INPUTS(
                  &Almond::SoundGraph::GetRandom<int>::Next,
                  &Almond::SoundGraph::GetRandom<int>::Reset,
                  &Almond::SoundGraph::GetRandom<int>::in_Array,
                  &Almond::SoundGraph::GetRandom<int>::in_Seed),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::GetRandom<int>::out_OnNext,
                  &Almond::SoundGraph::GetRandom<int>::out_OnReset,
                  &Almond::SoundGraph::GetRandom<int>::out_Element)
);

DESCRIBE_NODE(Almond::SoundGraph::GetRandom<int64_t>,
              NODE_INPUTS(
                  &Almond::SoundGraph::GetRandom<int64_t>::Next,
                  &Almond::SoundGraph::GetRandom<int64_t>::Reset,
                  &Almond::SoundGraph::GetRandom<int64_t>::in_Array,
                  &Almond::SoundGraph::GetRandom<int64_t>::in_Seed),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::GetRandom<int64_t>::out_OnNext,
                  &Almond::SoundGraph::GetRandom<int64_t>::out_OnReset,
                  &Almond::SoundGraph::GetRandom<int64_t>::out_Element)
);

DESCRIBE_NODE(Almond::SoundGraph::Random<int>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Random<int>::Next,
                  &Almond::SoundGraph::Random<int>::Reset,
                  &Almond::SoundGraph::Random<int>::in_Min,
                  &Almond::SoundGraph::Random<int>::in_Max,
                  &Almond::SoundGraph::Random<int>::in_Seed),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Random<int>::out_OnNext,
                  &Almond::SoundGraph::Random<int>::out_OnReset,
                  &Almond::SoundGraph::Random<int>::out_Value)
);

DESCRIBE_NODE(Almond::SoundGraph::Random<float>,
              NODE_INPUTS(
                  &Almond::SoundGraph::Random<float>::Next,
                  &Almond::SoundGraph::Random<float>::Reset,
                  &Almond::SoundGraph::Random<float>::in_Min,
                  &Almond::SoundGraph::Random<float>::in_Max,
                  &Almond::SoundGraph::Random<float>::in_Seed),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Random<float>::out_OnNext,
                  &Almond::SoundGraph::Random<float>::out_OnReset,
                  &Almond::SoundGraph::Random<float>::out_Value)
);

DESCRIBE_NODE(Almond::SoundGraph::Noise,
              NODE_INPUTS(
                  &Almond::SoundGraph::Noise::in_Seed,
                  &Almond::SoundGraph::Noise::in_Type),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Noise::out_Value)
);

DESCRIBE_NODE(Almond::SoundGraph::Sine,
              NODE_INPUTS(
                  &Almond::SoundGraph::Sine::ResetPhase,
                  &Almond::SoundGraph::Sine::in_Frequency,
                  &Almond::SoundGraph::Sine::in_PhaseOffset),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::Sine::out_Sine)
);

DESCRIBE_NODE(Almond::SoundGraph::ADEnvelope,
              NODE_INPUTS(
                  &Almond::SoundGraph::ADEnvelope::Trigger,
                  &Almond::SoundGraph::ADEnvelope::in_AttackTime,
                  &Almond::SoundGraph::ADEnvelope::in_DecayTime,
                  &Almond::SoundGraph::ADEnvelope::in_AttackCurve,
                  &Almond::SoundGraph::ADEnvelope::in_DecayCurve,
                  &Almond::SoundGraph::ADEnvelope::in_Looping),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::ADEnvelope::out_OnTrigger,
                  &Almond::SoundGraph::ADEnvelope::out_OnComplete,
                  &Almond::SoundGraph::ADEnvelope::out_OutEnvelope)
);


DESCRIBE_NODE(Almond::SoundGraph::RepeatTrigger,
              NODE_INPUTS(
                  &Almond::SoundGraph::RepeatTrigger::Start,
                  &Almond::SoundGraph::RepeatTrigger::Stop,
                  &Almond::SoundGraph::RepeatTrigger::in_Period),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::RepeatTrigger::out_Trigger)
);

DESCRIBE_NODE(Almond::SoundGraph::TriggerCounter,
              NODE_INPUTS(
                  &Almond::SoundGraph::TriggerCounter::Trigger,
                  &Almond::SoundGraph::TriggerCounter::Reset,
                  &Almond::SoundGraph::TriggerCounter::in_StartValue,
                  &Almond::SoundGraph::TriggerCounter::in_StepSize,
                  &Almond::SoundGraph::TriggerCounter::in_ResetCount),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::TriggerCounter::out_OnTrigger,
                  &Almond::SoundGraph::TriggerCounter::out_OnReset,
                  &Almond::SoundGraph::TriggerCounter::out_Count,
                  &Almond::SoundGraph::TriggerCounter::out_Value)
);

DESCRIBE_NODE(Almond::SoundGraph::DelayedTrigger,
              NODE_INPUTS(
                  &Almond::SoundGraph::DelayedTrigger::Trigger,
                  &Almond::SoundGraph::DelayedTrigger::Reset,
                  &Almond::SoundGraph::DelayedTrigger::in_DelayTime),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::DelayedTrigger::out_DelayedTrigger,
                  &Almond::SoundGraph::DelayedTrigger::out_OnReset)
);


DESCRIBE_NODE(Almond::SoundGraph::BPMToSeconds,
              NODE_INPUTS(
                  &Almond::SoundGraph::BPMToSeconds::in_BPM),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::BPMToSeconds::out_Seconds)
);

DESCRIBE_NODE(Almond::SoundGraph::NoteToFrequency<float>,
              NODE_INPUTS(
                  &Almond::SoundGraph::NoteToFrequency<float>::in_MIDINote),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::NoteToFrequency<float>::out_Frequency)
);

DESCRIBE_NODE(Almond::SoundGraph::NoteToFrequency<int>,
              NODE_INPUTS(
                  &Almond::SoundGraph::NoteToFrequency<int>::in_MIDINote),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::NoteToFrequency<int>::out_Frequency)
);

DESCRIBE_NODE(Almond::SoundGraph::FrequencyToNote,
              NODE_INPUTS(
                  &Almond::SoundGraph::FrequencyToNote::in_Frequency),
              NODE_OUTPUTS(
                  &Almond::SoundGraph::FrequencyToNote::out_MIDINote)
);

#include "choc/text/choc_StringUtilities.h"
#include <optional>

//=============================================================================
/**
	Utilities to procedurally registerand initialize node processor endpoints.
*/
namespace Almond::SoundGraph::EndpointUtilities
{
    namespace Impl
    {
        // TODO: remove  prefix from the members, maybe keep in_ / out_
        constexpr std::string_view RemovePrefixAndSuffix(std::string_view name)
        {
            if (Utils::StartsWith(name, "in_"))
                name.remove_prefix(sizeof("in_") - 1);
            else if (Utils::StartsWith(name, "out_"))
                name.remove_prefix(sizeof("out_") - 1);

            return name;
        }

        //=============================================================================
        /// Implementation of the RegisterEndpoints function. Parsing type data into
        /// node processor enpoints.
        template <typename T>
        static bool RegisterEndpointInputsImpl(NodeProcessor* node, T& v, std::string_view memberName)
        {
            using TMember = T;
            //constexpr bool isOutputEvent = std::is_same_v<TMember, Almond::SoundGraph::NodeProcessor::OutputEvent>;

            if constexpr (std::is_member_function_pointer_v<T>)
            {
            }
            /*else if constexpr (isOutputEvent)
            {
                node->AddOutEvent(Identifier(RemovePrefixAndSuffix(memberName)), v);
            }*/
            else
            {
                //const bool isArray = std::is_array_v<TMember>;
                //using TMemberDecay = std::conditional_t<isArray, std::remove_pointer_t<std::decay_t<TMember>>, std::decay_t<TMember>>;

                //const bool isArray = Type::is_array_v<TMember> || std::is_array_v<TMember> || Almond::Utils::StartsWith(pinName, "in_Array") || Almond::Utils::StartsWith(pinName, "out_Array");
                //constexpr bool isInput = /*isArray ? Almond::Utils::StartsWith(pinName, "in_") : */std::is_pointer_v<TMember>;

                //if constexpr (isInput)
                {
                    node->AddInStream(Identifier(RemovePrefixAndSuffix(memberName)));
                }
            }

            return true;
        }

        template <typename T>
        static bool RegisterEndpointOutputsImpl(NodeProcessor* node, T& v, std::string_view memberName)
        {
            using TMember = T;

            if constexpr (std::is_same_v<TMember, NodeProcessor::OutputEvent>)
            {
                node->AddOutEvent(Identifier(RemovePrefixAndSuffix(memberName)), v);
            }
            else
            {
                node->AddOutStream<TMember>(Identifier(RemovePrefixAndSuffix(memberName)), v);
            }

            return true;
        }

        template <typename T>
        static bool InitializeInputsImpl(NodeProcessor* node, T& v, std::string_view memberName)
        {
            using TMember = T;
            constexpr bool isInputEvent = std::is_member_function_pointer_v<T>;
            constexpr bool isOutputEvent = std::is_same_v<TMember, NodeProcessor::OutputEvent>;

            //? DBG
            //std::string_view str = typeid(TMember).name();

            if constexpr (isInputEvent || isOutputEvent)
            {
            }
            else
            {
                //const bool isArray = std::is_array_v<TMember>;
                //using TMemberDecay = std::conditional_t<isArray, std::remove_pointer_t<std::decay_t<TMember>>, std::decay_t<TMember>>;

                //const bool isArray = Type::is_array_v<TMember> || std::is_array_v<TMember> || Almond::Utils::StartsWith(pinName, "in_Array") || Almond::Utils::StartsWith(pinName, "out_Array");

                if constexpr (/*isArray ? Almond::Utils::StartsWith(pinName, "in_") : */std::is_pointer_v<
                    TMember>)
                    v = static_cast<TMember>(node->InValue(Identifier(RemovePrefixAndSuffix(memberName))).getRawData());
            }

            return true;
        }

        //=============================================================================
        template <typename TNodeType>
        static bool RegisterEndpoints(TNodeType* node)
        {
            static_assert(DescribedNode<TNodeType>::value);
            using InputsDescription = typename NodeDescription<TNodeType>::Inputs;
            using OutputsDescription = typename NodeDescription<TNodeType>::Outputs;

            const bool insResult = InputsDescription::ApplyToStaticType(
                [&node](const auto&... members)
                {
                    auto unpack = [&node, memberIndex = 0](auto memberPtr) mutable
                    {
                        using TMember = std::remove_reference_t<decltype(memberPtr)>;
                        constexpr bool isInputEvent = std::is_member_function_pointer_v<TMember>;
                        const std::string_view name = InputsDescription::MemberNames[memberIndex++];

                        if constexpr (isInputEvent)
                        {
                            // TODO: hook up fFlags (?)
                            return true;
                        }
                        else // output events also go here because they are wrapped into a callable object
                        {
                            return RegisterEndpointInputsImpl(node, node->*memberPtr, name);
                        }

                        return true;
                    };

                    return (unpack(members) && ...);
                });

            const bool outsResult = OutputsDescription::ApplyToStaticType(
                [&node](const auto&... members)
                {
                    auto unpack = [&node, memberIndex = 0](auto memberPtr) mutable
                    {
                        using TMember = std::remove_reference_t<decltype(memberPtr)>;
                        constexpr bool isInputEvent = std::is_member_function_pointer_v<TMember>;
                        const std::string_view name = OutputsDescription::MemberNames[memberIndex++];

                        if constexpr (isInputEvent)
                        {
                            return true;
                        }
                        else // output events also go here because they are wrapped into a callable object
                        {
                            return RegisterEndpointOutputsImpl(node, node->*memberPtr, name);
                        }

                        return true;
                    };

                    return (unpack(members) && ...);
                });

            return insResult && outsResult;
        }

        //=============================================================================
        template <typename TNodeType>
        static bool InitializeInputs(TNodeType* node)
        {
            static_assert(DescribedNode<TNodeType>::value);
            using InputsDescription = typename NodeDescription<TNodeType>::Inputs;

            return InputsDescription::ApplyToStaticType(
                [&node](const auto&... members)
                {
                    auto unpack = [&node, memberIndex = 0](auto memberPtr) mutable
                    {
                        using TMember = decltype(memberPtr);
                        constexpr bool isInputEvent = std::is_member_function_pointer_v<TMember>;
                        const std::string_view name = InputsDescription::MemberNames[memberIndex++];

                        //? DBG
                        //std::string_view str = typeid(TMember).name();

                        if constexpr (isInputEvent)
                            return true;
                        else
                            return InitializeInputsImpl(node, node->*memberPtr, name);
                    };
                    return (unpack(members) && ...);
                });
        }
    } // namespace Impl

    template <typename TNodeType>
    static bool RegisterEndpoints(TNodeType* node)
    {
        return Impl::RegisterEndpoints(node);
    }

    template <typename TNodeType>
    static bool InitializeInputs(TNodeType* node)
    {
        return Impl::InitializeInputs(node);
    }
} // Almond::SoundGraph::EndpointUtilities
