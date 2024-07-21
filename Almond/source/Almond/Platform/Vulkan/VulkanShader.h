#pragma once

#include <filesystem>
#include <unordered_set>

#include "Almond/Renderer/Shader.h"
#include "VulkanShaderResource.h"

#include "VulkanMemoryAllocator/vk_mem_alloc.h"

namespace Almond
{
    class VulkanShader : public Shader
    {
    public:
        struct ReflectionData
        {
            std::vector<ShaderResource::ShaderDescriptorSet> ShaderDescriptorSets;
            std::unordered_map<std::string, ShaderResourceDeclaration> Resources;
            std::unordered_map<std::string, ShaderBuffer> ConstantBuffers;
            std::vector<ShaderResource::PushConstantRange> PushConstantRanges;
        };

        VulkanShader() = default;
        VulkanShader(const std::string& path, bool forceCompile, bool disableOptimization);
        ~VulkanShader() override;
        void Release();

        void Reload(bool forceCompile = false) override;
        void RT_Reload(bool forceCompile) override;

        size_t GetHash() const override;

        void SetMacro(const std::string& name, const std::string& value) override
        {
        }

        const std::string& GetName() const override { return m_Name; }

        const std::unordered_map<std::string, ShaderBuffer>& GetShaderBuffers() const override
        {
            return m_ReflectionData.ConstantBuffers;
        }

        const std::unordered_map<std::string, ShaderResourceDeclaration>& GetResources() const override;
        void AddShaderReloadedCallback(const ShaderReloadedCallback& callback) override;

        bool TryReadReflectionData(StreamReader* serializer);

        void SerializeReflectionData(StreamWriter* serializer) const;

        void SetReflectionData(const ReflectionData& reflectionData);

        // Vulkan-specific
        const std::vector<VkPipelineShaderStageCreateInfo>& GetPipelineShaderStageCreateInfos() const
        {
            return m_PipelineShaderStageCreateInfos;
        }

        VkDescriptorSet GetDescriptorSet() const { return m_DescriptorSet; }
        VkDescriptorSetLayout GetDescriptorSetLayout(uint32_t set) const { return m_DescriptorSetLayouts.at(set); }
        std::vector<VkDescriptorSetLayout> GetAllDescriptorSetLayouts();

        ShaderResource::UniformBuffer& GetUniformBuffer(const uint32_t binding = 0, const uint32_t set = 0)
        {
            AL_CORE_ASSERT(m_ReflectionData.ShaderDescriptorSets.at(set).UniformBuffers.size() > binding);
            return m_ReflectionData.ShaderDescriptorSets.at(set).UniformBuffers.at(binding);
        }

        uint32_t GetUniformBufferCount(const uint32_t set = 0) const
        {
            if (m_ReflectionData.ShaderDescriptorSets.size() < set)
                return 0;

            return static_cast<uint32_t>(m_ReflectionData.ShaderDescriptorSets[set].UniformBuffers.size());
        }

        const std::vector<ShaderResource::ShaderDescriptorSet>& GetShaderDescriptorSets() const
        {
            return m_ReflectionData.ShaderDescriptorSets;
        }

        bool HasDescriptorSet(uint32_t set) const { return m_TypeCounts.contains(set); }

        const std::vector<ShaderResource::PushConstantRange>& GetPushConstantRanges() const
        {
            return m_ReflectionData.PushConstantRanges;
        }

        struct ShaderMaterialDescriptorSet
        {
            VkDescriptorPool Pool = nullptr;
            std::vector<VkDescriptorSet> DescriptorSets;
        };

        ShaderMaterialDescriptorSet AllocateDescriptorSet(uint32_t set = 0) const;
        ShaderMaterialDescriptorSet CreateDescriptorSets(uint32_t set = 0) const;
        ShaderMaterialDescriptorSet CreateDescriptorSets(uint32_t set, uint32_t numberOfSets);
        const VkWriteDescriptorSet* GetDescriptorSet(const std::string& name, uint32_t set = 0) const;

    private:
        void LoadAndCreateShaders(const std::map<VkShaderStageFlagBits, std::vector<uint32_t>>& shaderData);
        void CreateDescriptors();
        std::vector<VkPipelineShaderStageCreateInfo> m_PipelineShaderStageCreateInfos;

        std::filesystem::path m_AssetPath;
        std::string m_Name;
        bool m_DisableOptimization = false;

        std::map<VkShaderStageFlagBits, std::vector<uint32_t>> m_ShaderData;
        ReflectionData m_ReflectionData;

        std::vector<VkDescriptorSetLayout> m_DescriptorSetLayouts;
        VkDescriptorSet m_DescriptorSet;
        //VkDescriptorPool m_DescriptorPool = nullptr;

        std::unordered_map<uint32_t, std::vector<VkDescriptorPoolSize>> m_TypeCounts;
        friend class ShaderCache;
        friend class ShaderPack;
        friend class VulkanShaderCompiler;
    };
}
