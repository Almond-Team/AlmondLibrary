#pragma once

#include "Almond/Core/Ref.h"

struct GLFWwindow;

namespace Almond
{
    class RendererContext : public RefCounted
    {
    public:
        RendererContext() = default;
        ~RendererContext() override = default;

        virtual void Init() = 0;

        static Ref<RendererContext> Create();
    };
}
