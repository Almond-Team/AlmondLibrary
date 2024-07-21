#pragma once

#include "Almond/Core/Ref.h"

namespace Almond
{
    struct StorageBufferSpecification
    {
        bool GPUOnly = true;
        std::string DebugName;
    };

    class StorageBuffer : public RefCounted
    {
    public:
        ~StorageBuffer() override = default;
        virtual void SetData(const void* data, uint32_t size, uint32_t offset = 0) = 0;
        virtual void RT_SetData(const void* data, uint32_t size, uint32_t offset = 0) = 0;
        virtual void Resize(uint32_t newSize) = 0;

        static Ref<StorageBuffer> Create(uint32_t size, const StorageBufferSpecification& specification);
    };
}
