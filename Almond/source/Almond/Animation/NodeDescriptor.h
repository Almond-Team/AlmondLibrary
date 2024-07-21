#pragma once

#include "NodeProcessor.h"

#include "Almond/Reflection/TypeDescriptor.h"

#include <choc/text/choc_StringUtilities.h>
#include <optional>

namespace Almond::AnimationGraph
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


    namespace EndpointUtilities
    {
        namespace Impl
        {
            constexpr std::string_view RemovePrefixAndSuffix(std::string_view name)
            {
                if (Utils::StartsWith(name, "in_"))
                    name.remove_prefix(sizeof("in_") - 1);
                else if (Utils::StartsWith(name, "out_"))
                    name.remove_prefix(sizeof("out_") - 1);

                return name;
            }


            template <typename T>
            static bool RegisterEndpointInputsImpl(NodeProcessor* node, T& v, std::string_view memberName)
            {
                using TMember = T;

                if constexpr (std::is_member_function_pointer_v<T>)
                {
                }
                else
                {
                    node->AddInStream(Identifier(RemovePrefixAndSuffix(memberName)));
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

                if constexpr (isInputEvent || isOutputEvent)
                {
                }
                else
                {
                    if constexpr (std::is_pointer_v<TMember>)
                        v = static_cast<TMember>(node->InValue(Identifier(RemovePrefixAndSuffix(memberName))).
                                                       getRawData());
                }

                return true;
            }


            template <typename TNodeType>
            static bool RegisterEndpoints(TNodeType* node)
            {
                static_assert(DescribedNode<TNodeType>::value);
                using InputsDescription = typename NodeDescription<TNodeType>::Inputs;
                using OutputsDescription = typename NodeDescription<TNodeType>::Outputs;

                const bool insResult = InputsDescription::ApplyToStaticType([&node](const auto&... members)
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

                const bool outsResult = OutputsDescription::ApplyToStaticType([&node](const auto&... members)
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

                            if constexpr (isInputEvent)
                                return true;
                            else
                                return InitializeInputsImpl(node, node->*memberPtr, name);
                        };
                        return (unpack(members) && ...);
                    });
            }
        }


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
    }
}

#ifndef NODE_INPUTS
#define NODE_INPUTS(...) __VA_ARGS__
#endif // !NODE_INPUTS

#ifndef NODE_OUTPUTS
#define NODE_OUTPUTS(...) __VA_ARGS__
#endif // !NODE_OUTPUTS

#ifndef DESCRIBE_NODE
#define DESCRIBE_NODE(NodeType, InputList, OutputList)                                         \
	DESCRIBED_TAGGED(NodeType, Almond::AnimationGraph::TagInputs, InputList)                    \
	DESCRIBED_TAGGED(NodeType, Almond::AnimationGraph::TagOutputs, OutputList)                  \
	                                                                                           \
	template<> struct Almond::AnimationGraph::NodeDescription<NodeType>                         \
	{                                                                                          \
		using Inputs = Almond::Type::Description<NodeType, Almond::AnimationGraph::TagInputs>;   \
		using Outputs = Almond::Type::Description<NodeType, Almond::AnimationGraph::TagOutputs>; \
	};
#endif // !DESCRIBE_NODE
