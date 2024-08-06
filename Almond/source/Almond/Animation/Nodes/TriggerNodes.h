#pragma once
#include "Almond/Animation/NodeDescriptor.h"
#include "Almond/Animation/NodeProcessor.h"

#define DECLARE_ID(name) static constexpr Identifier name{ #name }

namespace Almond::AnimationGraph
{
    struct BoolTrigger : NodeProcessor
    {
        struct IDs
        {
            DECLARE_ID(Trigger);

        private:
            IDs() = delete;
        };

        explicit BoolTrigger(const char* dbgName, const UUID& id, uint32_t);

        bool* in_Value = &DefaultValue;
        bool* in_TriggerIfTrue = &DefaultTriggerIfTrue;
        bool* in_TriggerIfFalse = &DefaultTriggerIfFalse;

        // Runtime default for the above inputs.  Editor defaults are set to the same values (see AnimationGraphNodes.cpp)
        // Individual graphs can override these defaults, in which case the values are saved in this->DefaultValuePlugs
        inline static bool DefaultValue = false;
        inline static bool DefaultTriggerIfTrue = true;
        inline static bool DefaultTriggerIfFalse = false;

        OutputEvent out_OnTrigger;

        void Init(const Skeleton*) override;
        float Process(float) override;
    };
} // namespace Almond::AnimationGraph


DESCRIBE_NODE(Almond::AnimationGraph::BoolTrigger,
              NODE_INPUTS(
                  &Almond::AnimationGraph::BoolTrigger::in_Value,
                  &Almond::AnimationGraph::BoolTrigger::in_TriggerIfTrue,
                  & Almond::AnimationGraph::BoolTrigger::in_TriggerIfFalse),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::BoolTrigger::out_OnTrigger)
);


#undef DECLARE_ID
