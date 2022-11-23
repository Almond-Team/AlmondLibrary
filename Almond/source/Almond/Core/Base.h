#pragma once

#include "PlatformDetection.h"

#include <memory>

#ifdef AL_DEBUG
	#if defined(AL_PLATFORM_WINDOWS)
		#define AL_DEBUGBREAK() __debugbreak()
	#elif defined(AL_PLATFORM_LINUX)
		#include <signal.h>
		#define AL_DEBUGBREAK() raise(SIGTRAP)
	#else
		#error "Platform doesn't support debugbreak yet!"
	#endif
	#define AL_ENABLE_ASSERTS
#else
	#define AL_DEBUGBREAK()
#endif

#define AL_EXPAND_MACRO(x) x
#define AL_STRINGIFY_MACRO(x) #x

#define BIT(x) (1 << x)

#define AL_BIND_EVENT_FN(fn) [this](auto&&... args) -> decltype(auto) { return this->fn(std::forward<decltype(args)>(args)...); }

namespace Almond {

	template<typename T>
	using Scope = std::unique_ptr<T>;
	template<typename T, typename ... Args>
	constexpr Scope<T> CreateScope(Args&& ... args)
	{
		return std::make_unique<T>(std::forward<Args>(args)...);
	}

	template<typename T>
	using Ref = std::shared_ptr<T>;
	template<typename T, typename ... Args>
	constexpr Ref<T> CreateRef(Args&& ... args)
	{
		return std::make_shared<T>(std::forward<Args>(args)...);
	}

}

#include "Almond/Core/Logger/Log.h"
#include "Almond/Core/Logger/Assert.h"
