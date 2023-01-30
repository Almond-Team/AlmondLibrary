#include "alpch.h"
#include "Vulkan.h"

#include "VulkanContext.h"
#include "VulkanDiagnostics.h"

namespace Almond::Utils {

	void VulkanLoadDebugUtilsExtensions(VkInstance instance)
	{
		fpSetDebugUtilsObjectNameEXT = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(vkGetInstanceProcAddr(instance, "vkSetDebugUtilsObjectNameEXT"));
		if (fpSetDebugUtilsObjectNameEXT == nullptr)
		{
			fpSetDebugUtilsObjectNameEXT = [](VkDevice device, const VkDebugUtilsObjectNameInfoEXT* pNameInfo) { return VK_SUCCESS; };
		}

		fpCmdBeginDebugUtilsLabelEXT = reinterpret_cast<PFN_vkCmdBeginDebugUtilsLabelEXT>(vkGetInstanceProcAddr(instance, "vkCmdBeginDebugUtilsLabelEXT"));
		if (fpCmdBeginDebugUtilsLabelEXT == nullptr)
		{
			fpCmdBeginDebugUtilsLabelEXT = [](VkCommandBuffer commandBuffer, const VkDebugUtilsLabelEXT* pLabelInfo) {};
		}

		fpCmdEndDebugUtilsLabelEXT = reinterpret_cast<PFN_vkCmdEndDebugUtilsLabelEXT>(vkGetInstanceProcAddr(instance, "vkCmdEndDebugUtilsLabelEXT"));
		if (fpCmdEndDebugUtilsLabelEXT == nullptr)
		{
			fpCmdEndDebugUtilsLabelEXT = [](VkCommandBuffer commandBuffer) {};
		}

		fpCmdInsertDebugUtilsLabelEXT = reinterpret_cast<PFN_vkCmdInsertDebugUtilsLabelEXT>(vkGetInstanceProcAddr(instance, "vkCmdInsertDebugUtilsLabelEXT"));
		if (fpCmdInsertDebugUtilsLabelEXT == nullptr)
		{
			fpCmdInsertDebugUtilsLabelEXT = [](VkCommandBuffer commandBuffer, const VkDebugUtilsLabelEXT* pLabelInfo) {};
		}
	}

	static const char* StageToString(VkPipelineStageFlagBits stage)
	{
		switch (stage)
		{
			case VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT: return "VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT";
			case VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT: return "VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT";
		}
		AL_CORE_ASSERT(false);
		return nullptr;
	}

	void RetrieveDiagnosticCheckpoints()
	{
		if (!VulkanContext::GetCurrentDevice()->GetPhysicalDevice()->IsExtensionSupported(VK_NV_DEVICE_DIAGNOSTIC_CHECKPOINTS_EXTENSION_NAME)) return;

		{
			constexpr uint32_t checkpointCount = 4;
			VkCheckpointDataNV data[checkpointCount];
			for (auto& i : data)
			{
				i.sType = VK_STRUCTURE_TYPE_CHECKPOINT_DATA_NV;
			}

			uint32_t retrievedCount = checkpointCount;
			vkGetQueueCheckpointDataNV(::Almond::VulkanContext::GetCurrentDevice()->GetGraphicsQueue(), &retrievedCount, data);
			AL_CORE_ERROR("RetrieveDiagnosticCheckpoints (Graphics Queue):");
			for (const auto& i : data)
			{
				auto* checkpoint = static_cast<VulkanCheckpointData*>(i.pCheckpointMarker);
				AL_CORE_ERROR("Checkpoint: {0} (stage: {1})", static_cast<char*>(checkpoint->Data), StageToString(i.stage));
			}
		}
		{
			constexpr uint32_t checkpointCount = 4;
			VkCheckpointDataNV data[checkpointCount];
			for (auto& i : data)
			{
				i.sType = VK_STRUCTURE_TYPE_CHECKPOINT_DATA_NV;
			}

			uint32_t retrievedCount = checkpointCount;
			vkGetQueueCheckpointDataNV(::Almond::VulkanContext::GetCurrentDevice()->GetComputeQueue(), &retrievedCount, data);
			AL_CORE_ERROR("RetrieveDiagnosticCheckpoints (Compute Queue):");
			for (const auto& i : data)
			{
				const auto checkpoint = static_cast<VulkanCheckpointData*>(i.pCheckpointMarker);
				AL_CORE_ERROR("Checkpoint: {0} (stage: {1})", static_cast<char*>(checkpoint->Data), StageToString(i.stage));
			}
		}
		//__debugbreak();
	}
}