#pragma once

#include "Almond/Renderer/IndexBuffer.h"

#include "Almond/Core/Buffer.h"

#include "VulkanAllocator.h"

namespace Almond
{
    class VulkanIndexBuffer : public IndexBuffer
    {
    public:
        VulkanIndexBuffer(uint64_t size);
        VulkanIndexBuffer(const void* data, uint64_t size = 0);
        ~VulkanIndexBuffer() override;

        virtual void SetData(void* buffer, uint64_t size, uint64_t offset = 0) override;
        void Bind() const override;

        uint32_t GetCount() const override { return static_cast<uint32_t>(m_Size) / static_cast<uint32_t>(sizeof(uint32_t)); }

        uint64_t GetSize() const override { return m_Size; }
        RendererID GetRendererID() const override;

        VkBuffer GetVulkanBuffer() { return m_VulkanBuffer; }

    private:
        uint64_t m_Size = 0;
        Buffer m_LocalData;

        VkBuffer m_VulkanBuffer = nullptr;
        VmaAllocation m_MemoryAllocation;
    };
}
