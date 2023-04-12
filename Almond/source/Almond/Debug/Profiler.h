#pragma once

#define AL_ENABLE_PROFILING !AL_DIST

#if AL_ENABLE_PROFILING 
#include <optick.h>
#endif

#if AL_ENABLE_PROFILING
#define AL_PROFILE_FRAME(...)           OPTICK_FRAME(__VA_ARGS__)
#define AL_PROFILE_FUNC(...)            OPTICK_EVENT(__VA_ARGS__)
#define AL_PROFILE_TAG(NAME, ...)       OPTICK_TAG(NAME, __VA_ARGS__)
#define AL_PROFILE_SCOPE_DYNAMIC(NAME)  OPTICK_EVENT_DYNAMIC(NAME)
#define AL_PROFILE_THREAD(...)          OPTICK_THREAD(__VA_ARGS__)
#else
#define AL_PROFILE_FRAME(...)
#define AL_PROFILE_FUNC(...)
#define AL_PROFILE_TAG(NAME, ...) 
#define AL_PROFILE_SCOPE_DYNAMIC(NAME)
#define AL_PROFILE_THREAD(...)
#endif
