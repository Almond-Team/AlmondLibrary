#pragma once

#include "Almond/Renderer/Pipeline.h"

#include "Vulkan.h"
#include "VulkanShader.h"
#include <map>

namespace Almond
{
    class VulkanPipeline : public Pipeline
    {
    public:
        VulkanPipeline(const PipelineSpecification& spec);
        ~VulkanPipeline() override;

        PipelineSpecification& GetSpecification() override { return m_Specification; }
        const PipelineSpecification& GetSpecification() const override { return m_Specification; }

        void Invalidate() override;

        virtual Ref<Shader> GetShader() const override { return m_Specification.Shader; }

        bool IsDynamicLineWidth() const;

        VkPipeline GetVulkanPipeline() const { return m_VulkanPipeline; }
        VkPipelineLayout GetVulkanPipelineLayout() const { return m_PipelineLayout; }

    private:
        PipelineSpecification m_Specification;

        VkPipelineLayout m_PipelineLayout = nullptr;
        VkPipeline m_VulkanPipeline = nullptr;
        VkPipelineCache m_PipelineCache = nullptr;
    };
}
