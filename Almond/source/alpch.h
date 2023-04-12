#pragma once

#ifdef AL_PLATFORM_WINDOWS
    #include <Windows.h>
#endif

#include <memory>
#include <vector>
#include <string>
#include <array>
#include <unordered_map>
#include <functional>
#include <algorithm>
#include <random>

#include <fstream>

#include <Almond/Core/Base.h>
#include <Almond/Core/Logger/Log.h>
#include <Almond/Events/Event.h>
#include <Almond/Core/Memory.h>
#include <Almond/Core/Delegate.h>

// Jolt (Safety because this file has to be included before all other Jolt headers, at all times)
#ifdef AL_DEBUG // NOTE(Emily): This is a bit of a hacky fix for some dark magic that happens in Jolt
                // 				We'll need to address this in future.
    #define JPH_ENABLE_ASSERTS
#endif
#include <Jolt/Jolt.h>
