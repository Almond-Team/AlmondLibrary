#pragma once

#include "Almond/Core/Base.h"
#include "Almond/Core/Events/Event.h"
#include "Almond/Renderer/RendererContext.h"

#include <functional>
#include <filesystem>

#include <vulkan/vulkan.h> // NOTE(Emily): This ensures that the first inclusion of GLFW defines
//			   Vulkan exclusive procs before include guards trip.
#include <GLFW/glfw3.h>

namespace Almond
{
    struct WindowSpecification
    {
        std::string Title = "Almond";
        uint32_t Width = 1600;
        uint32_t Height = 900;
        bool Decorated = true;
        bool Fullscreen = false;
        bool VSync = true;
        std::filesystem::path IconPath;
    };

    class VulkanSwapChain;

    class Window
    {
    public:
        using EventCallbackFn = std::function<void(Event&)>;

        Window(WindowSpecification specifWindowSpecification);
        ~Window();

        virtual void Init();
        virtual void ProcessEvents();
        virtual void SwapBuffers();

        uint32_t GetWidth() const { return m_Data.Width; }
        uint32_t GetHeight() const { return m_Data.Height; }

        virtual std::pair<uint32_t, uint32_t> GetSize() const { return {m_Data.Width, m_Data.Height}; }
        virtual std::pair<float, float> GetWindowPos() const;

        // Window attributes
        virtual void SetEventCallback(const EventCallbackFn& callback) { m_Data.EventCallback = callback; }
        virtual void SetVSync(bool enabled);
        virtual bool IsVSync() const;
        virtual void SetResizable(bool resizable) const;

        virtual void Maximize();
        virtual void CenterWindow();

        virtual const std::string& GetTitle() const { return m_Data.Title; }
        virtual void SetTitle(const std::string& title);

        void* GetNativeWindow() const { return m_Window; }

        virtual Ref<RendererContext> GetRenderContext() { return m_RendererContext; }
        virtual VulkanSwapChain& GetSwapChain();

        static Window* Create(const WindowSpecification& specification = WindowSpecification());

    private:
        virtual void Shutdown();
        GLFWwindow* m_Window;
        GLFWcursor* m_ImGuiMouseCursors[9] = {nullptr};
        WindowSpecification m_Specification;

        struct WindowData
        {
            std::string Title;
            uint32_t Width, Height;

            EventCallbackFn EventCallback;
        };

        WindowData m_Data;
        float m_LastFrameTime = 0.0f;

        Ref<RendererContext> m_RendererContext;
        VulkanSwapChain* m_SwapChain;
    };
}
