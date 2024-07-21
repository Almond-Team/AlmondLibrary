#pragma once

#include "vulkan/vulkan.h"

namespace Almond::Vulkan
{
    VkDescriptorSetAllocateInfo DescriptorSetAllocInfo(const VkDescriptorSetLayout* layouts, uint32_t count = 1,
                                                       VkDescriptorPool pool = nullptr);

    VkSampler CreateSampler(const VkSamplerCreateInfo& samplerCreateInfo);
    void DestroySampler(VkSampler sampler);
}
