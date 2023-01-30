#include "ALpch.h"

#include <ranges>

#include "Almond/Core/Input.h"
#include "WindowsWindow.h"

#include "Almond/Core/Application.h"
#include "Almond/ImGui/ImGui.h"

#include <GLFW/glfw3.h>
#include <imgui/imgui_internal.h>

using namespace Almond;

void Input::Update()
{
	// Cleanup disconnected controller
	for (auto it = s_Controllers.begin(); it != s_Controllers.end(); )
	{
		if (const int id = it->first; glfwJoystickPresent(id) != GLFW_TRUE)
		{
			it = s_Controllers.erase(it);
		}
		else
		{
			++it;
		}
	}

	// Update controllers
	for (int id = GLFW_JOYSTICK_1; id < GLFW_JOYSTICK_LAST; id++)
	{
		if (glfwJoystickPresent(id) == GLFW_TRUE)
		{
			Controller& controller = s_Controllers[id];
			controller.ID = id;
			controller.Name = glfwGetJoystickName(id);

			int buttonCount;
			const unsigned char* buttons = glfwGetJoystickButtons(id, &buttonCount);
			for (int i = 0; i < buttonCount; i++)
			{
				controller.ButtonStates[i] = buttons[i] == GLFW_PRESS;
			}

			int axisCount;
			const float* axes = glfwGetJoystickAxes(id, &axisCount);
			for (int i = 0; i < axisCount; i++)
			{
				controller.AxisStates[i] = axes[i];
			}

			int hatCount;
			const unsigned char* hats = glfwGetJoystickHats(id, &hatCount);
			for (int i = 0; i < hatCount; i++)
			{
				controller.HatStates[i] = hats[i];
			}
		}
	}
}

bool Input::IsKeyPressed(KeyCode keycode)
{
	const bool enableImGui = Application::Get().GetSpecification().EnableImGui;
	if (!enableImGui)
	{
		const auto& window = dynamic_cast<WindowsWindow&>(Application::Get().GetWindow());
		const auto state = glfwGetKey(static_cast<GLFWwindow*>(window.GetNativeWindow()), static_cast<int32_t>(keycode));
		return state == GLFW_PRESS || state == GLFW_REPEAT;
	}

	ImGuiContext* context = ImGui::GetCurrentContext();
	bool pressed = false;
	for (const ImGuiViewport* viewport : context->Viewports)
	{
		if (!viewport->PlatformUserData) continue;

		GLFWwindow* windowHandle = *static_cast<GLFWwindow**>(viewport->PlatformUserData); // First member is GLFWwindow
		if (!windowHandle) continue;
		const auto state = glfwGetKey(windowHandle, static_cast<int32_t>(keycode));
		if (state == GLFW_PRESS || state == GLFW_REPEAT)
		{
			pressed = true;
			break;
		}
	}
	return pressed;
}

bool Input::IsMouseButtonPressed(MouseButton button)
{
	const bool enableImGui = Application::Get().GetSpecification().EnableImGui;
	if (!enableImGui)
	{
		const auto& window = dynamic_cast<WindowsWindow&>(Application::Get().GetWindow());
		const auto state = glfwGetMouseButton(static_cast<GLFWwindow*>(window.GetNativeWindow()), static_cast<int32_t>(button));
		return state == GLFW_PRESS;
	}

	ImGuiContext* context = ImGui::GetCurrentContext();
	bool pressed = false;
	for (const ImGuiViewport* viewport : context->Viewports)
	{
		if (!viewport->PlatformUserData) continue;

		GLFWwindow* windowHandle = *static_cast<GLFWwindow**>(viewport->PlatformUserData); // First member is GLFWwindow
		if (!windowHandle) continue;

		const auto state = glfwGetMouseButton(windowHandle, static_cast<int32_t>(button));
		if (state == GLFW_PRESS || state == GLFW_REPEAT)
		{
			pressed = true;
			break;
		}
	}
	return pressed;
}

std::pair<float, float> Input::GetMousePosition()
{
	const auto& window = dynamic_cast<WindowsWindow&>(Application::Get().GetWindow());

	double x, y;
	glfwGetCursorPos(static_cast<GLFWwindow*>(window.GetNativeWindow()), &x, &y);
	return { static_cast<float>(x), static_cast<float>(y) };
}

float Input::GetMouseX()
{
	return  GetMousePosition().first;
}

float Input::GetMouseY()
{
	return  GetMousePosition().second;
}

// TODO: A better way to do this is to handle it internally, and simply move the cursor the opposite side
//		of the screen when it reaches the edge
void Input::SetCursorMode(CursorMode mode)
{
	const auto& window = dynamic_cast<WindowsWindow&>(Application::Get().GetWindow());
	glfwSetInputMode(static_cast<GLFWwindow*>(window.GetNativeWindow()), GLFW_CURSOR, GLFW_CURSOR_NORMAL + static_cast<int>(mode));

	if (Application::Get().GetSpecification().EnableImGui)
	{
		UI::SetInputEnabled(mode == CursorMode::Normal);
	}
}

CursorMode Input::GetCursorMode()
{
	const auto& window = dynamic_cast<WindowsWindow&>(Application::Get().GetWindow());
	return static_cast<CursorMode>(glfwGetInputMode(static_cast<GLFWwindow*>(window.GetNativeWindow()), GLFW_CURSOR) - GLFW_CURSOR_NORMAL);
}

bool Input::IsControllerPresent(int id)
{
	return s_Controllers.contains(id);
}

std::vector<int> Input::GetConnectedControllerIDs()
{
	std::vector<int> ids;
	ids.reserve(s_Controllers.size());
	for (const auto id : s_Controllers | std::views::keys)
	{
		ids.emplace_back(id);
	}

	return ids;
}

const Controller* Input::GetController(int id)
{
	if (!IsControllerPresent(id)) return nullptr;

	return &s_Controllers.at(id);
}

std::string_view Input::GetControllerName(int id)
{
	if (!IsControllerPresent(id)) return {};

	return s_Controllers.at(id).Name;
}

bool Input::IsControllerButtonPressed(int controllerID, int button)
{
	if (!IsControllerPresent(controllerID)) return false;

	const Controller& controller = s_Controllers.at(controllerID);
	if (!controller.ButtonStates.contains(button)) return false;

	return controller.ButtonStates.at(button);
}

float Input::GetControllerAxis(int controllerID, int axis)
{
	if (!IsControllerPresent(controllerID)) return 0.0f;

	const Controller& controller = s_Controllers.at(controllerID);
	if (!controller.AxisStates.contains(axis)) return 0.0f;

	return controller.AxisStates.at(axis);
}

uint8_t Input::GetControllerHat(int controllerID, int hat)
{
	if (!IsControllerPresent(controllerID)) return 0;

	const Controller& controller = s_Controllers.at(controllerID);
	if (!controller.HatStates.contains(hat)) return 0;

	return controller.HatStates.at(hat);
}