#pragma once

#include "Almond/Core/Timestep.h"
#include "Almond/Core/Timer.h"
#include "Almond/Core/Window.h"
#include "Almond/Core/Layers/LayerStack.h"
#include "Almond/Renderer/RendererConfig.h"

#include "Almond/Events/ApplicationEvent.h"

#include "Almond/ImGui/ImGuiLayer.h"
#include <queue>

namespace Almond
{
	struct ApplicationSpecification
	{
<<<<<<< HEAD
		std::string Name = "Almond";
=======
		std::string Name = "Hazel";
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
		uint32_t WindowWidth = 1600, WindowHeight = 900;
		bool WindowDecorated = false;
		bool Fullscreen = false;
		bool VSync = true;
		std::string WorkingDirectory;
		bool StartMaximized = true;
		bool Resizable = true;
		bool EnableImGui = true;
		// ScriptEngineConfig ScriptConfig;
		RendererConfig RenderConfig{};
	};

	class Application
	{
		using EventCallbackFn = std::function<void(Event&)>;

	public:
		Application(const ApplicationSpecification& specification);
		virtual ~Application();

		void Run();
		void Close();

		virtual void OnInit() {}
		virtual void OnShutdown();
		virtual void OnUpdate(Timestep ts) {}

		virtual void OnEvent(Event& event);

		void PushLayer(Layer* layer);
		void PushOverlay(Layer* layer);
		void PopLayer(Layer* layer);
		void PopOverlay(Layer* layer);
		void RenderImGui();

		void AddEventCallback(const EventCallbackFn& eventCallback) { m_EventCallbacks.push_back(eventCallback); }

		void SetShowStats(bool show) { m_ShowStats = show; }

		template<typename Func>
		void QueueEvent(Func&& func)
		{
			m_EventQueue.push(func);
		}

		/// Creates & Dispatches an event either immediately, or adds it to an event queue which will be proccessed at the end of each frame
		template<typename TEvent, bool DispatchImmediately = false, typename... TEventArgs>
		void DispatchEvent(TEventArgs&&... args)
		{
			static_assert(std::is_assignable_v<Event, TEvent>);

			std::shared_ptr<TEvent> event = std::make_shared<TEvent>(std::forward<TEventArgs>(args)...);
			if constexpr (DispatchImmediately)
			{
				OnEvent(*event);
			}
			else
			{
				std::scoped_lock<std::mutex> lock(m_EventQueueMutex);
				m_EventQueue.push([event](){ Application::Get().OnEvent(*event); });
			}
		}


		Window& GetWindow() const { return *m_Window; }
		
		static inline Application& Get() { return *s_Instance; }

		[[nodiscard]] Timestep GetTimestep() const { return m_TimeStep; }
		[[nodiscard]] Timestep GetFrametime() const { return m_Frametime; }
		[[nodiscard]] float GetTotalCPUTime() const { return m_CPUTime; }
		[[nodiscard]] float GetTime() const; // TODO: This should be in "Platform"

		static const char* GetConfigurationName();
		static const char* GetPlatformName();

		[[nodiscard]] const ApplicationSpecification& GetSpecification() const { return m_Specification; }

		[[nodiscard]] PerformanceProfiler* GetPerformanceProfiler() const { return m_Profiler; }

		ImGuiLayer* GetImGuiLayer() { return m_ImGuiLayer; }
	private:
		void ProcessEvents();

		bool OnWindowResize(WindowResizeEvent& e);
		bool OnWindowMinimize(WindowMinimizeEvent& e);
		bool OnWindowClose(WindowCloseEvent& e);
	private:
		std::unique_ptr<Window> m_Window;
		ApplicationSpecification m_Specification;
		bool m_Running = true, m_Minimized = false;
		LayerStack m_LayerStack;
		ImGuiLayer* m_ImGuiLayer;
		Timestep m_Frametime;
		Timestep m_TimeStep;
		PerformanceProfiler* m_Profiler = nullptr; // TODO: Should be null in Dist
		bool m_ShowStats = true;

		std::mutex m_EventQueueMutex;
		std::queue<std::function<void()>> m_EventQueue;
		std::vector<EventCallbackFn> m_EventCallbacks;

		float m_CPUTime = 0.0f;
		float m_LastFrameTime = 0.0f;

		static Application* s_Instance;
	};

	// Implemented by CLIENT
	Application* CreateApplication(int argc, char** argv);
}

