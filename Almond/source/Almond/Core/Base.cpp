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

		AL_CORE_TRACE_TAG("Core", "Almond Engine {}", static_cast<const char*>(ALMOND_BUILD_ID));
		AL_CORE_TRACE_TAG("Core", "Initializing...");
	}

	void ShutdownCore()
	{
		AL_CORE_TRACE_TAG("Core", "Shutting down...");

		Log::Shutdown();
	}
}