#pragma once
#include "Almond/Animation/NodeDescriptor.h"
#include "Almond/Animation/NodeProcessor.h"
#include "Almond/Core/UUID.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/log_base.hpp>
#undef GLM_ENABLE_EXPERIMENTAL

namespace Almond::AnimationGraph
{
    template <typename T>
    struct Add : NodeProcessor
    {
        explicit Add(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value1 = nullptr; //? this indirection is still not ideal
        T* in_Value2 = nullptr;
        T out_Out{0};

        float Process(float) override
        {
            out_Out = (*in_Value1) + (*in_Value2);
            return 0.0f;
        }
    };


    template <typename T>
    struct Subtract : NodeProcessor
    {
        Subtract(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value1 = nullptr;
        T* in_Value2 = nullptr;
        T out_Out{0};

        float Process(float) override
        {
            out_Out = (*in_Value1) - (*in_Value2);
            return 0.0f;
        }
    };


    template <typename T>
    struct Multiply : NodeProcessor
    {
        explicit Multiply(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value = nullptr;
        T* in_Multiplier = nullptr;
        T out_Out{0};

        float Process(float) override
        {
            out_Out = (*in_Value) * (*in_Multiplier);
            return 0.0f;
        }
    };


    template <typename T>
    struct Divide : NodeProcessor
    {
        explicit Divide(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value = nullptr;
        T* in_Divisor = nullptr;
        T out_Out{0};

        float Process(float) override
        {
            if ((*in_Divisor) == T(0))
                out_Out = T(-1);
            else
                out_Out = (*in_Value) / (*in_Divisor);
            return 0.0f;
        }
    };


    struct Modulo : NodeProcessor
    {
        explicit Modulo(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        int* in_Value = nullptr;
        int* in_Divisor = nullptr;
        int out_Out{0};

        float Process(float) override
        {
            out_Out = (*in_Value) % (*in_Divisor);
            return 0.0f;
        }
    };


    struct Power : NodeProcessor
    {
        explicit Power(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        float* in_Base = nullptr;
        float* in_Exponent = nullptr;
        float out_Out{0.0f};

        float Process(float timestep) override
        {
            out_Out = glm::pow((*in_Base), (*in_Exponent));
            return 0.0;
        }
    };


    struct Log : NodeProcessor
    {
        explicit Log(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        float* in_Value = nullptr;
        float* in_Base = nullptr;
        float out_Out{0.0f};

        float Process(float) override
        {
            out_Out = glm::log((*in_Value), (*in_Base));
            return 0.0f;
        }
    };


    template <typename T>
    struct Min : NodeProcessor
    {
        explicit Min(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value1 = nullptr;
        T* in_Value2 = nullptr;
        T out_Value{0};

        float Process(float) override
        {
            out_Value = glm::min((*in_Value1), (*in_Value2));
            return 0.0f;
        }
    };


    template <typename T>
    struct Max : NodeProcessor
    {
        explicit Max(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value1 = nullptr;
        T* in_Value2 = nullptr;
        T out_Value{0};

        float Process(float) override
        {
            out_Value = glm::max((*in_Value1), (*in_Value2));
            return 0.0f;
        }
    };


    template <typename T>
    struct Clamp : NodeProcessor
    {
        explicit Clamp(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value = nullptr;
        T* in_Min = nullptr;
        T* in_Max = nullptr;
        T out_Value{0};

        float Process(float) override
        {
            out_Value = glm::clamp((*in_Value), (*in_Min), (*in_Max));
            return 0.0f;
        }
    };


    template <typename T>
    struct MapRange : NodeProcessor
    {
        explicit MapRange(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value = nullptr;
        T* in_InRangeMin = nullptr;
        T* in_InRangeMax = nullptr;
        T* in_OutRangeMin = nullptr;
        T* in_OutRangeMax = nullptr;
        bool* in_Clamped = nullptr;

        T out_Value{0};

        float Process(float) override
        {
            const bool clamped = (*in_Clamped);
            const T value = clamped ? glm::clamp((*in_Value), (*in_InRangeMin), (*in_InRangeMax)) : (*in_Value);
            const float t = static_cast<float>(value) / ((*in_InRangeMax) - (*in_InRangeMin));

            out_Value = glm::mix((*in_OutRangeMin), (*in_OutRangeMax), t);
            return 0.0f;
        }
    };
} //Almond::AnimationGraph


DESCRIBE_NODE(Almond::AnimationGraph::Add<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Add<float>::in_Value1,
                  &Almond::AnimationGraph::Add<float>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Add<float>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::Add<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Add<int>::in_Value1,
                  &Almond::AnimationGraph::Add<int>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Add<int>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::Subtract<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Subtract<float>::in_Value1,
                  &Almond::AnimationGraph::Subtract<float>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Subtract<float>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::Subtract<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Subtract<int>::in_Value1,
                  &Almond::AnimationGraph::Subtract<int>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Subtract<int>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::Multiply<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Multiply<float>::in_Value,
                  &Almond::AnimationGraph::Multiply<float>::in_Multiplier),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Multiply<float>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::Multiply<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Multiply<int>::in_Value,
                  &Almond::AnimationGraph::Multiply<int>::in_Multiplier),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Multiply<int>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::Divide<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Divide<float>::in_Value,
                  &Almond::AnimationGraph::Divide<float>::in_Divisor),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Divide<float>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::Divide<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Divide<int>::in_Value,
                  &Almond::AnimationGraph::Divide<int>::in_Divisor),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Divide<int>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::Power,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Power::in_Base,
                  &Almond::AnimationGraph::Power::in_Exponent),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Power::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::Log,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Log::in_Base,
                  &Almond::AnimationGraph::Log::in_Value),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Log::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::Modulo,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Modulo::in_Value,
                  &Almond::AnimationGraph::Modulo::in_Divisor),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Modulo::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::Min<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Min<float>::in_Value1,
                  &Almond::AnimationGraph::Min<float>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Min<float>::out_Value)
);

DESCRIBE_NODE(Almond::AnimationGraph::Min<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Min<int>::in_Value1,
                  &Almond::AnimationGraph::Min<int>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Min<int>::out_Value)
);

DESCRIBE_NODE(Almond::AnimationGraph::Max<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Max<float>::in_Value1,
                  &Almond::AnimationGraph::Max<float>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Max<float>::out_Value)
);

DESCRIBE_NODE(Almond::AnimationGraph::Max<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Max<int>::in_Value1,
                  &Almond::AnimationGraph::Max<int>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Max<int>::out_Value)
);

DESCRIBE_NODE(Almond::AnimationGraph::Clamp<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Clamp<float>::in_Value,
                  &Almond::AnimationGraph::Clamp<float>::in_Min,
                  &Almond::AnimationGraph::Clamp<float>::in_Max),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Clamp<float>::out_Value)
);

DESCRIBE_NODE(Almond::AnimationGraph::Clamp<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Clamp<int>::in_Value,
                  &Almond::AnimationGraph::Clamp<int>::in_Min,
                  &Almond::AnimationGraph::Clamp<int>::in_Max),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Clamp<int>::out_Value)
);

DESCRIBE_NODE(Almond::AnimationGraph::MapRange<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::MapRange<float>::in_Value,
                  &Almond::AnimationGraph::MapRange<float>::in_InRangeMin,
                  &Almond::AnimationGraph::MapRange<float>::in_InRangeMax,
                  &Almond::AnimationGraph::MapRange<float>::in_OutRangeMin,
                  &Almond::AnimationGraph::MapRange<float>::in_OutRangeMax,
                  &Almond::AnimationGraph::MapRange<float>::in_Clamped),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::MapRange<float>::out_Value)
);

DESCRIBE_NODE(Almond::AnimationGraph::MapRange<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::MapRange<int>::in_Value,
                  &Almond::AnimationGraph::MapRange<int>::in_InRangeMin,
                  &Almond::AnimationGraph::MapRange<int>::in_InRangeMax,
                  &Almond::AnimationGraph::MapRange<int>::in_OutRangeMin,
                  &Almond::AnimationGraph::MapRange<int>::in_OutRangeMax,
                  &Almond::AnimationGraph::MapRange<int>::in_Clamped),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::MapRange<int>::out_Value)
);
