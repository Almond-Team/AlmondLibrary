#pragma once

#include "Base.h"
#include "Logger/Log.h"

#ifdef AL_PLATFORM_WINDOWS
	#define AL_DEBUG_BREAK __debugbreak()
#elif defined(AL_COMPILER_CLANG)
	#define AL_DEBUG_BREAK __builtin_debugtrap()
#else
	#define AL_DEBUG_BREAK
#endif

#ifdef AL_DEBUG
	#define AL_ENABLE_ASSERTS
#endif

#define AL_ENABLE_VERIFY

#ifdef AL_ENABLE_ASSERTS
	#ifdef AL_COMPILER_CLANG
		#define AL_CORE_ASSERT_MESSAGE_INTERNAL(...)  ::Almond::Log::PrintAssertMessage(::Almond::Log::Type::Core, "Assertion Failed", ##__VA_ARGS__)
		#define AL_ASSERT_MESSAGE_INTERNAL(...)  ::Almond::Log::PrintAssertMessage(::Almond::Log::Type::Client, "Assertion Failed", ##__VA_ARGS__)
	#else
		#define AL_CORE_ASSERT_MESSAGE_INTERNAL(...)  ::Almond::Log::PrintAssertMessage(::Almond::Log::Type::Core, "Assertion Failed" __VA_OPT__(,) __VA_ARGS__)
		#define AL_ASSERT_MESSAGE_INTERNAL(...)  ::Almond::Log::PrintAssertMessage(::Almond::Log::Type::Client, "Assertion Failed" __VA_OPT__(,) __VA_ARGS__)
	#endif

	#define AL_CORE_ASSERT(condition, ...) do { if(!(condition)) { AL_CORE_ASSERT_MESSAGE_INTERNAL(__VA_ARGS__); AL_DEBUG_BREAK; } } while(0)
	#define AL_ASSERT(condition, ...) do { if(!(condition)) { AL_ASSERT_MESSAGE_INTERNAL(__VA_ARGS__); AL_DEBUG_BREAK; } } while(0)
#else
	#define AL_CORE_ASSERT(condition, ...) ((void) (condition))
	#define AL_ASSERT(condition, ...) ((void) (condition))
#endif

#ifdef AL_ENABLE_VERIFY
	#ifdef AL_COMPILER_CLANG
		#define AL_CORE_VERIFY_MESSAGE_INTERNAL(...)  ::Almond::Log::PrintAssertMessage(::Almond::Log::Type::Core, "Verify Failed", ##__VA_ARGS__)
		#define AL_VERIFY_MESSAGE_INTERNAL(...)  ::Almond::Log::PrintAssertMessage(::Almond::Log::Type::Client, "Verify Failed", ##__VA_ARGS__)
	#else
		#define AL_CORE_VERIFY_MESSAGE_INTERNAL(...)  ::Almond::Log::PrintAssertMessage(::Almond::Log::Type::Core, "Verify Failed" __VA_OPT__(,) __VA_ARGS__)
		#define AL_VERIFY_MESSAGE_INTERNAL(...)  ::Almond::Log::PrintAssertMessage(::Almond::Log::Type::Client, "Verify Failed" __VA_OPT__(,) __VA_ARGS__)
	#endif

	#define AL_CORE_VERIFY(condition, ...) { if(!(condition)) { AL_CORE_VERIFY_MESSAGE_INTERNAL(__VA_ARGS__); AL_DEBUG_BREAK; } }
	#define AL_VERIFY(condition, ...) { if(!(condition)) { AL_VERIFY_MESSAGE_INTERNAL(__VA_ARGS__); AL_DEBUG_BREAK; } }
#else
	#define AL_CORE_VERIFY(condition, ...) ((void) (condition))
	#define AL_VERIFY(condition, ...) ((void) (condition))
#endif
