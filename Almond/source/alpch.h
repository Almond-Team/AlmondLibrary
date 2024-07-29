#pragma once

#ifdef AL_PLATFORM_WINDOWS
#include <Windows.h>
#endif

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <cstdarg>
#include <csignal>
#include <filesystem>
#include <fstream>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <set>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>
#include <filesystem>
#include <thread>

#include "Almond/Core/Version.h"
#include <Almond/Core/Assert.h>
#include <Almond/Core/Base.h>
#include <Almond/Core/Events/Event.h>
#include <Almond/Core/Logger/Log.h>
#include <Almond/Core/Memory.h>
#include <Almond/Core/Delegate.h>

// Jolt (Safety because this file has to be included before all other Jolt headers, at all times)
#ifdef AL_DEBUG // NOTE(Emily): This is a bit of a hacky fix for some dark magic that happens in Jolt
// 				We'll need to address this in the future.
#define JPH_ENABLE_ASSERTS
#endif
#include <Jolt/Jolt.h>
