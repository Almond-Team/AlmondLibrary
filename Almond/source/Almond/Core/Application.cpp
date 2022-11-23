#include "alpch.h"
#include "Application.h"

#include <ranges>

#include "Almond/Core/Logger/Log.h"

#include "Almond/Renderer/Renderer.h"

#include "Almond/Core/Input.h"
#include "Almond/Utils/PlatformUtils.h"

using namespace Almond;

Application* Application::s_Instance = nullptr;

Application::Application(ApplicationSpecification specification)
	: m_Specification(std::move(specification))
{
	AL_PROFILE_FUNCTION();

	AL_CORE_ASSERT(!s_Instance, "Application already exists!")
	s_Instance = this;

	// Set working directory here
	if (!m_Specification.WorkingDirectory.empty())
	{
		std::filesystem::current_path(m_Specification.WorkingDirectory);
	}

	m_Window = Window::Create(WindowProps(m_Specification.Name));
	m_Window->SetEventCallback(AL_BIND_EVENT_FN(Application::OnEvent));

	Renderer::Init();

	m_ImGuiLayer = new ImGuiLayer();
	PushOverlay(m_ImGuiLayer);
}

Application::~Application()
{
	AL_PROFILE_FUNCTION();

	Renderer::Shutdown();
}

void Application::PushLayer(Layer* layer)
{
	AL_PROFILE_FUNCTION();

	m_LayerStack.PushLayer(layer);
	layer->OnAttach();
}

void Application::PushOverlay(Layer* layer)
{
	AL_PROFILE_FUNCTION();

	m_LayerStack.PushOverlay(layer);
	layer->OnAttach();
}

void Application::Close()
{
	m_Running = false;
}

void Application::OnEvent(Event& e)
{
	AL_PROFILE_FUNCTION();

	EventDispatcher dispatcher(e);
	dispatcher.Dispatch<WindowCloseEvent>(AL_BIND_EVENT_FN(Application::OnWindowClose));
	dispatcher.Dispatch<WindowResizeEvent>(AL_BIND_EVENT_FN(Application::OnWindowResize));

	for (const auto& it : std::ranges::reverse_view(m_LayerStack))
	{
		if (e.Handled) break;
		it->OnEvent(e);
	}
}

void Application::Run()
{
	AL_PROFILE_FUNCTION();

	while (m_Running)
	{
		AL_PROFILE_SCOPE("RunLoop");

		const float time = Time::GetTime();
		const auto timestep = Timestep(time - m_LastFrameTime);
		m_LastFrameTime = time;

		if (!m_Minimized)
		{
			{
				AL_PROFILE_SCOPE("LayerStack OnUpdate");

				for (Layer* layer : m_LayerStack)
				{
					layer->OnUpdate(timestep);
				}
			}

			m_ImGuiLayer->Begin();
			{
				AL_PROFILE_SCOPE("LayerStack OnImGuiRender");

				for (Layer* layer : m_LayerStack)
				{
					layer->OnImGuiRender();
				}
			}
			m_ImGuiLayer->End();
		}

		m_Window->OnUpdate();
	}
}

bool Application::OnWindowClose(WindowCloseEvent& e)
{
	m_Running = false;
	return true;
}

bool Application::OnWindowResize(const WindowResizeEvent& e)
{
	AL_PROFILE_FUNCTION();

	if (e.GetWidth() == 0 || e.GetHeight() == 0)
	{
		m_Minimized = true;
		return false;
	}

	m_Minimized = false;
	Renderer::OnWindowResize(e.GetWidth(), e.GetHeight());

	return false;
}
