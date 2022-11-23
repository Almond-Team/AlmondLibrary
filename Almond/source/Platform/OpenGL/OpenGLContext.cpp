#include "alpch.h"
#include "OpenGLContext.h"

#include <GLFW/glfw3.h>
#include <glad/glad.h>

using namespace Almond;

OpenGLContext::OpenGLContext(GLFWwindow* windowHandle)
	: m_WindowHandle(windowHandle)
{
	AL_CORE_ASSERT(windowHandle, "Window handle is null!")
}

void OpenGLContext::Init()
{
	AL_PROFILE_FUNCTION();

	glfwMakeContextCurrent(m_WindowHandle);
	const int status = gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress));
	AL_CORE_ASSERT(status, "Failed to initialize Glad!")

	AL_CORE_INFO("OpenGL Info:");
	AL_CORE_INFO("  Vendor: {0}", reinterpret_cast<const char*>(glGetString(GL_VENDOR)));
	AL_CORE_INFO("  Renderer: {0}", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
	AL_CORE_INFO("  Version: {0}", reinterpret_cast<const char*>(glGetString(GL_VERSION)));

	AL_CORE_ASSERT(GLVersion.major > 4 || (GLVersion.major == 4 && GLVersion.minor >= 5), "Almond requires at least OpenGL version 4.5!")
}

void OpenGLContext::SwapBuffers()
{
	AL_PROFILE_FUNCTION();

	glfwSwapBuffers(m_WindowHandle);
}