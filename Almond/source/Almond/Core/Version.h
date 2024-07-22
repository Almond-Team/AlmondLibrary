#pragma once

#define AL_VERSION "2024.1"

//
// Build Configuration
//
#if defined(AL_DEBUG)
    #define AL_BUILD_CONFIG_NAME "Debug"
#elif defined(AL_RELEASE)
    #define AL_BUILD_CONFIG_NAME "Release"
#elif defined(AL_DIST)
    #define AL_BUILD_CONFIG_NAME "Dist"
#else
    #error Undefined configuration?
#endif

//
// Build Platform
//
#if defined(AL_PLATFORM_WINDOWS)
    #define AL_BUILD_PLATFORM_NAME "Windows x64"
#elif defined(AL_PLATFORM_LINUX)
    #define AL_BUILD_PLATFORM_NAME "Linux"
#else
    #define AL_BUILD_PLATFORM_NAME "Unknown"
#endif

#define AL_VERSION_LONG "Almond " AL_VERSION " (" AL_BUILD_PLATFORM_NAME " " AL_BUILD_CONFIG_NAME ")"