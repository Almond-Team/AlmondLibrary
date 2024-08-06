#pragma once
#include "Almond/Animation/NodeDescriptor.h"
#include "Almond/Animation/NodeProcessor.h"
#include "Almond/Core/UUID.h"

namespace Almond::AnimationGraph
{
    template <typename T>
    struct CheckEqual : NodeProcessor
    {
        explicit CheckEqual(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value1 = nullptr; //? this indirection is still not ideal
        T* in_Value2 = nullptr;
        bool out_Out{false};

        float Process(float timestep) override
        {
            out_Out = (*in_Value1 == *in_Value2);
            return timestep;
        }
    };


    template <typename T>
    struct CheckNotEqual : NodeProcessor
    {
        explicit CheckNotEqual(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value1 = nullptr; //? this indirection is still not ideal
        T* in_Value2 = nullptr;
        bool out_Out{false};

        float Process(float timestep) override
        {
            out_Out = (*in_Value1 != *in_Value2);
            return timestep;
        }
    };


    template <typename T>
    struct CheckLess : NodeProcessor
    {
        explicit CheckLess(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value1 = nullptr; //? this indirection is still not ideal
        T* in_Value2 = nullptr;
        bool out_Out{false};

        float Process(float timestep) override
        {
            out_Out = (*in_Value1 < *in_Value2);
            return timestep;
        }
    };


    template <typename T>
    struct CheckLessEqual : NodeProcessor
    {
        explicit CheckLessEqual(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value1 = nullptr; //? this indirection is still not ideal
        T* in_Value2 = nullptr;
        bool out_Out{false};

        float Process(float timestep) override
        {
            out_Out = (*in_Value1 <= *in_Value2);
            return timestep;
        }
    };


    template <typename T>
    struct CheckGreater : NodeProcessor
    {
        explicit CheckGreater(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value1 = nullptr; //? this indirection is still not ideal
        T* in_Value2 = nullptr;
        bool out_Out{false};

        float Process(float timestep) override
        {
            out_Out = (*in_Value1 > *in_Value2);
            return timestep;
        }
    };


    template <typename T>
    struct CheckGreaterEqual : NodeProcessor
    {
        explicit CheckGreaterEqual(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        T* in_Value1 = nullptr; //? this indirection is still not ideal
        T* in_Value2 = nullptr;
        bool out_Out{false};

        float Process(float timestep) override
        {
            out_Out = (*in_Value1 >= *in_Value2);
            return timestep;
        }
    };


    struct And : NodeProcessor
    {
        explicit And(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        bool* in_Value1 = nullptr; //? this indirection is still not ideal
        bool* in_Value2 = nullptr;
        bool out_Out{false};

        float Process(float timestep) override
        {
            out_Out = *in_Value1 && *in_Value2;
            return timestep;
        }
    };


    struct Or : NodeProcessor
    {
        explicit Or(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        bool* in_Value1 = nullptr; //? this indirection is still not ideal
        bool* in_Value2 = nullptr;
        bool out_Out{false};

        float Process(float timestep) override
        {
            out_Out = *in_Value1 || *in_Value2;
            return timestep;
        }
    };


    struct Not : NodeProcessor
    {
        explicit Not(const char* dbgName, const UUID& id, uint32_t) : NodeProcessor(dbgName, id)
        {
            EndpointUtilities::RegisterEndpoints(this);
        }

        void Init(const Skeleton*) override
        {
            EndpointUtilities::InitializeInputs(this);
        }

        bool* in_Value = nullptr; //? this indirection is still not ideal
        bool out_Out{false};

        float Process(float timestep) override
        {
            out_Out = !*in_Value;
            return timestep;
        }
    };
} //Almond::AnimationGraph


DESCRIBE_NODE(Almond::AnimationGraph::CheckEqual<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::CheckEqual<int>::in_Value1,
                  &Almond::AnimationGraph::CheckEqual<int>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::CheckEqual<int>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::CheckNotEqual<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::CheckNotEqual<int>::in_Value1,
                  &Almond::AnimationGraph::CheckNotEqual<int>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::CheckNotEqual<int>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::CheckLess<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::CheckLess<int>::in_Value1,
                  &Almond::AnimationGraph::CheckLess<int>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::CheckLess<int>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::CheckLessEqual<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::CheckLessEqual<int>::in_Value1,
                  &Almond::AnimationGraph::CheckLessEqual<int>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::CheckLessEqual<int>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::CheckGreater<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::CheckGreater<int>::in_Value1,
                  &Almond::AnimationGraph::CheckGreater<int>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::CheckGreater<int>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::CheckGreaterEqual<int>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::CheckGreaterEqual<int>::in_Value1,
                  &Almond::AnimationGraph::CheckGreaterEqual<int>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::CheckGreaterEqual<int>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::CheckEqual<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::CheckEqual<float>::in_Value1,
                  &Almond::AnimationGraph::CheckEqual<float>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::CheckEqual<float>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::CheckNotEqual<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::CheckNotEqual<float>::in_Value1,
                  &Almond::AnimationGraph::CheckNotEqual<float>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::CheckNotEqual<float>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::CheckLess<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::CheckLess<float>::in_Value1,
                  &Almond::AnimationGraph::CheckLess<float>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::CheckLess<float>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::CheckLessEqual<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::CheckLessEqual<float>::in_Value1,
                  &Almond::AnimationGraph::CheckLessEqual<float>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::CheckLessEqual<float>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::CheckGreater<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::CheckGreater<float>::in_Value1,
                  &Almond::AnimationGraph::CheckGreater<float>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::CheckGreater<float>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::CheckGreaterEqual<float>,
              NODE_INPUTS(
                  &Almond::AnimationGraph::CheckGreaterEqual<float>::in_Value1,
                  &Almond::AnimationGraph::CheckGreaterEqual<float>::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::CheckGreaterEqual<float>::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::And,
              NODE_INPUTS(
                  &Almond::AnimationGraph::And::in_Value1,
                  &Almond::AnimationGraph::And::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::And::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::Or,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Or::in_Value1,
                  &Almond::AnimationGraph::Or::in_Value2),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Or::out_Out)
);

DESCRIBE_NODE(Almond::AnimationGraph::Not,
              NODE_INPUTS(
                  &Almond::AnimationGraph::Not::in_Value),
              NODE_OUTPUTS(
                  &Almond::AnimationGraph::Not::out_Out)
);
