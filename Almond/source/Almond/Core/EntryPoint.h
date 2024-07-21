#pragma once

#include "Almond/Core/Application.h"

extern Almond::Application* Almond::CreateApplication(int argc, char** argv);
inline bool g_ApplicationRunning = true;

namespace Almond {

	int Main(int argc, char** argv)
	{
		while (g_ApplicationRunning)
		{
			InitializeCore();
			Application* app = CreateApplication(argc, argv);
			AL_CORE_ASSERT(app, "Client Application is null!");
			app->Run();
			delete app;
			ShutdownCore();
		}
		return 0;
	}

}

#if AL_DIST && AL_PLATFORM_WINDOWS

int APIENTRY WinMain(HINSTANCE hInst, HINSTANCE hInstPrev, PSTR cmdline, int cmdshow)
{
	return Almond::Main(__argc, __argv);
}

#else

int main(int argc, char** argv)
{
	return Almond::Main(argc, argv);
}

#endif
