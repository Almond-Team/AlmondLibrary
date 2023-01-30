#include "alpch.h"
#include "Base.h"

#include "Logger/Log.h"
#include "Memory.h"

// TODO: convert to parameter
#define ALMOND_BUILD_ID "v0.1a"

namespace Almond {

	void InitializeCore()
	{
		Allocator::Init();
		Log::Init();

		AL_CORE_TRACE("Almond Engine {}", static_cast<const char*>(ALMOND_BUILD_ID));
		AL_CORE_TRACE("Initializing...");
	}

	void ShutdownCore()
	{
		AL_CORE_TRACE("Shutting down...");

		Log::Shutdown();
	}
}