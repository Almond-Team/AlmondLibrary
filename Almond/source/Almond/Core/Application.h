#pragma once

#include "Almond/Core/Base.h"

#include "Almond/Core/Window.h"
#include "Almond/Core/Layers/LayerStack.h"
#include "Almond/Events/Event.h"
#include "Almond/Events/ApplicationEvent.h"

#include "Almond/ImGui/ImGuiLayer.h"

int main(int argc, char** argv);

namespace Almond {

	struct ApplicationCommandLineArgs
	{
		int Count = 0;
		char** Args = nullptr;

		const char* operator[](const int index) const
		{
			AL_CORE_ASSERT(index < Count)
			return Args[index];
		}
	};

	struct ApplicationSpecification
	{
		std::string Name = "Almond Application";
		std::string WorkingDirectory;
		ApplicationCommandLineArgs CommandLineArgs;
	};

	class Application
	{
	public:
		Application(ApplicationSpecification specification);
		virtual ~Application();

		void OnEvent(Event& e);

		void PushLayer(Layer* layer);
		void PushOverlay(Layer* layer);

		[[nodiscard]] Window& GetWindow() const { return *m_Window; }

		void Close();

		[[nodiscard]] ImGuiLayer* GetImGuiLayer() const { return m_ImGuiLayer; }

		static Application& Get() { return *s_Instance; }

		[[nodiscard]] const ApplicationSpecification& GetSpecification() const { return m_Specification; }

	private:
		void Run();
		bool OnWindowClose(WindowCloseEvent& e);
		bool OnWindowResize(const WindowResizeEvent& e);

	private:
		ApplicationSpecification m_Specification;
		Scope<Window> m_Window;
		ImGuiLayer* m_ImGuiLayer;
		bool m_Running = true;
		bool m_Minimized = false;
		LayerStack m_LayerStack;
		float m_LastFrameTime = 0.0f;

	private:
		static Application* s_Instance;
		friend int ::main(int argc, char** argv);
	};

	// To be defined in CLIENT
	Application* CreateApplication(ApplicationCommandLineArgs args);

}

