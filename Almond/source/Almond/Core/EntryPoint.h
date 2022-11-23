#pragma once

#include "Almond/Core/Base.h"
#include "Almond/Core/Application.h"

#ifdef AL_PLATFORM_WINDOWS

int main(int argc, char** argv)
{
	Almond::Log::Init();

	AL_PROFILE_BEGIN_SESSION("Startup", "HazelProfile-Startup.json");
	const auto app = Almond::CreateApplication({ argc, argv });
	AL_PROFILE_END_SESSION();

	AL_PROFILE_BEGIN_SESSION("Runtime", "HazelProfile-Runtime.json");
	app->Run();
	AL_PROFILE_END_SESSION();

	AL_PROFILE_BEGIN_SESSION("Shutdown", "HazelProfile-Shutdown.json");
	delete app;
	AL_PROFILE_END_SESSION();
}

#endif