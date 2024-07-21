#pragma once

#include "Almond/Renderer/VertexBuffer.h"

#include "Almond/Core/Buffer.h"

#include "VulkanAllocator.h"

namespace Almond
{
    class VulkanVertexBuffer : public VertexBuffer
    {
    public:
        VulkanVertexBuffer(const void* data, uint64_t size, VertexBufferUsage usage = VertexBufferUsage::Static);
        VulkanVertexBuffer(uint64_t size, VertexBufferUsage usage = VertexBufferUsage::Dynamic);

        ~VulkanVertexBuffer() override;

        virtual void SetData(void* buffer, uint64_t size, uint64_t offset = 0) override;
        virtual void RT_SetData(void* buffer, uint64_t size, uint64_t offset = 0) override;

        void Bind() const override
        {
        }

        uint32_t GetSize() const override { return static_cast<const uint32_t>(m_Size); }
        RendererID GetRendererID() const override { return 0; }

        VkBuffer GetVulkanBuffer() const { return m_VulkanBuffer; }

    private:
        uint64_t m_Size = 0;
        Buffer m_LocalData;

        VkBuffer m_VulkanBuffer = nullptr;
        VmaAllocation m_MemoryAllocation;
    };
}
