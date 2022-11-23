#include "alpch.h"
#include "Window.h"

#ifdef AL_PLATFORM_WINDOWS
	#include "Platform/Windows/WindowsWindow.h"
#endif

using namespace Almond;

Scope<Window> Window::Create(const WindowProps& props)
{
	#ifdef AL_PLATFORM_WINDOWS
		return CreateScope<WindowsWindow>(props);
	#else
		AL_CORE_ASSERT(false, "Unknown platform!")
		return nullptr;
	#endif
}