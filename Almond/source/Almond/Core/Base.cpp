#include "alpch.h"
#include "Base.h"

#include "Logger/Log.h"
#include "Memory.h"

namespace Almond {

	void InitializeCore()
	{
		Allocator::Init();
		Log::Init();

		AL_CORE_TRACE_TAG("Core", "Almond Engine {}", AL_VERSION);
		AL_CORE_TRACE_TAG("Core", "Initializing...");
	}

	void ShutdownCore()
	{
		AL_CORE_TRACE_TAG("Core", "Shutting down...");
		
		Log::Shutdown();
	}

}
