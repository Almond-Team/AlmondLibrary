#pragma once

#include <string>
#include "Vulkan.h"
#include "VulkanDevice.h"
#include "VulkanMemoryAllocator/vk_mem_alloc.h"

#include "Almond/Renderer/GPUStats.h"

namespace Almond
{
    class VulkanAllocator
    {
    public:
        VulkanAllocator() = default;
        VulkanAllocator(const std::string& tag);
        ~VulkanAllocator();

        //void Allocate(VkMemoryRequirements requirements, VkDeviceMemory* dest, VkMemoryPropertyFlags flags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

        VmaAllocation AllocateBuffer(const VkBufferCreateInfo& bufferCreateInfo, VmaMemoryUsage usage,
                                     VkBuffer& outBuffer);
        VmaAllocation AllocateImage(VkImageCreateInfo imageCreateInfo, VmaMemoryUsage usage, VkImage& outImage,
                                    VkDeviceSize* allocatedSize = nullptr);
        static void Free(VmaAllocation allocation);
        static void DestroyImage(VkImage image, VmaAllocation allocation);
        static void DestroyBuffer(VkBuffer buffer, VmaAllocation allocation);

        template <typename T>
        T* MapMemory(VmaAllocation allocation)
        {
            T* mappedMemory;
            vmaMapMemory(VulkanAllocator::GetVMAAllocator(), allocation, (void**)&mappedMemory);
            return mappedMemory;
        }

        static void UnmapMemory(VmaAllocation allocation);

        static void DumpStats();
        static GPUMemoryStats GetStats();

        static void Init(Ref<VulkanDevice> device);
        static void Shutdown();

        static VmaAllocator& GetVMAAllocator();

    private:
        std::string m_Tag;
    };
}
