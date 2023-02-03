#pragma once

#ifdef AL_PLATFORM_WINDOWS
#define AL_DEBUG_BREAK __debugbreak()
#else
#define AL_DEBUG_BREAK
#endif

#ifdef AL_DEBUG
<<<<<<< HEAD
#define AL_ENABLE_ASSERTS
#endif

#define AL_ENABLE_VERIFY
=======
// #define AL_ENABLE_ASSERTS
#endif

// #define AL_ENABLE_VERIFY
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

#ifdef AL_ENABLE_ASSERTS
#define AL_CORE_ASSERT_MESSAGE_INTERNAL(...)  ::Almond::Log::PrintAssertMessage(::Almond::Log::Type::Core, "Assertion Failed", __VA_ARGS__)
#define AL_ASSERT_MESSAGE_INTERNAL(...)  ::Almond::Log::PrintAssertMessage(::Almond::Log::Type::Client, "Assertion Failed", __VA_ARGS__)

#define AL_CORE_ASSERT(condition, ...) { if(!(condition)) { AL_CORE_ASSERT_MESSAGE_INTERNAL(__VA_ARGS__); AL_DEBUG_BREAK; } }
#define AL_ASSERT(condition, ...) { if(!(condition)) { AL_ASSERT_MESSAGE_INTERNAL(__VA_ARGS__); AL_DEBUG_BREAK; } }
#else
#define AL_CORE_ASSERT(condition, ...)
#define AL_ASSERT(condition, ...)
#endif

#ifdef AL_ENABLE_VERIFY
#define AL_CORE_VERIFY_MESSAGE_INTERNAL(...)  ::Almond::Log::PrintAssertMessage(::Almond::Log::Type::Core, "Verify Failed", __VA_ARGS__)
#define AL_VERIFY_MESSAGE_INTERNAL(...)  ::Almond::Log::PrintAssertMessage(::Almond::Log::Type::Client, "Verify Failed", __VA_ARGS__)

#define AL_CORE_VERIFY(condition, ...) { if(!(condition)) { AL_CORE_VERIFY_MESSAGE_INTERNAL(__VA_ARGS__); AL_DEBUG_BREAK; } }
#define AL_VERIFY(condition, ...) { if(!(condition)) { AL_VERIFY_MESSAGE_INTERNAL(__VA_ARGS__); AL_DEBUG_BREAK; } }
#else
#define AL_CORE_VERIFY(condition, ...)
#define AL_VERIFY(condition, ...)
#endif