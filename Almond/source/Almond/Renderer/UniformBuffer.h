#pragma once

#include "Almond/Core/Ref.h"

namespace Almond
{
    class UniformBuffer : public RefCounted
    {
    public:
        ~UniformBuffer() override
        {
        }

        virtual void SetData(const void* data, uint32_t size, uint32_t offset = 0) = 0;
        virtual void RT_SetData(const void* data, uint32_t size, uint32_t offset = 0) = 0;

        static Ref<UniformBuffer> Create(uint32_t size);
    };
}
