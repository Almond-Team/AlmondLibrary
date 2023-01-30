#pragma once
#include "Application.h"

#ifdef AL_PLATFORM_WINDOWS

inline bool g_ApplicationRunning = true;

namespace Almond
{
	inline int Main(int argc, char** argv)
	{
		while (g_ApplicationRunning)
		{
			Almond::InitializeCore();
			Almond::Application* app = Almond::CreateApplication(argc, argv);
			AL_CORE_ASSERT(app, "Client Application is null!");
			app->Run();
			delete app;
			Almond::ShutdownCore();
		}

		return 0;
	}

}

#ifdef AL_DIST

int APIENTRY WinMain(HINSTANCE hInst, HINSTANCE hInstPrev, PSTR cmdline, int cmdshow)
{
	return Almond::Main(__argc, __argv);
}

#else

int main(int argc, char** argv)
{
	return Almond::Main(argc, argv);
}

#endif // AL_DIST

#endif // AL_PLATFORM_WINDOWS
