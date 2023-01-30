#pragma once

#include "Almond/Renderer/Pipeline.h"
#include "VulkanShader.h"

namespace Almond {

	class VulkanPipeline : public Pipeline
	{
	public:
		VulkanPipeline(const PipelineSpecification& spec);
		virtual ~VulkanPipeline();

		virtual PipelineSpecification& GetSpecification() override { return m_Specification; }
		virtual const PipelineSpecification& GetSpecification() const override { return m_Specification; }

		virtual void Invalidate() override;
		virtual void SetUniformBuffer(Ref<UniformBuffer> uniformBuffer, uint32_t binding, uint32_t set = 0) override;

		virtual void Bind() override;

		VkPipeline GetVulkanPipeline() const { return m_VulkanPipeline; }
		VkPipelineLayout GetVulkanPipelineLayout() const { return m_PipelineLayout; }
		VkDescriptorSet GetDescriptorSet(uint32_t set = 0) const
		{
			AL_CORE_ASSERT(m_DescriptorSets.DescriptorSets.size() > set);
			return m_DescriptorSets.DescriptorSets[set];
		}

		const std::vector<VkDescriptorSet>& GetDescriptorSets() const { return m_DescriptorSets.DescriptorSets;	}

		void RT_SetUniformBuffer(Ref<UniformBuffer> uniformBuffer, uint32_t binding, uint32_t set = 0);
	private:
		PipelineSpecification m_Specification;

		VkPipelineLayout m_PipelineLayout = nullptr;
		VkPipeline m_VulkanPipeline = nullptr;
		VkPipelineCache m_PipelineCache = nullptr;
		VulkanShader::ShaderMaterialDescriptorSet m_DescriptorSets;
	};

}
