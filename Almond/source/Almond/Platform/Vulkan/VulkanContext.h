#pragma once

#include "Almond/Renderer/Renderer.h"

#include "VulkanDevice.h"
#include "VulkanSwapChain.h"

struct GLFWwindow;

namespace Almond
{
    class VulkanContext : public RendererContext
    {
    public:
        VulkanContext();
        ~VulkanContext() override;

        void Init() override;

        Ref<VulkanDevice> GetDevice() { return m_Device; }

        static VkInstance GetInstance() { return s_VulkanInstance; }

        static Ref<VulkanContext> Get() { return Ref<VulkanContext>(Renderer::GetContext()); }
        static Ref<VulkanDevice> GetCurrentDevice() { return Get()->GetDevice(); }

    private:
        // Devices
        Ref<VulkanPhysicalDevice> m_PhysicalDevice;
        Ref<VulkanDevice> m_Device;

        // Vulkan instance
        inline static VkInstance s_VulkanInstance;
#if 0
		VkDebugReportCallbackEXT m_DebugReportCallback = VK_NULL_HANDLE;
#endif
        VkDebugUtilsMessengerEXT m_DebugUtilsMessenger = VK_NULL_HANDLE;
        VkPipelineCache m_PipelineCache = nullptr;

        VulkanSwapChain m_SwapChain;
    };
}
