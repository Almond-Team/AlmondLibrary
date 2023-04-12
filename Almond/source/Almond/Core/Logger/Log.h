#pragma once

#include "Almond/Core/Base.h"
#include "Almond/Core/Logger/LogCustomFormatters.h"

#include "spdlog/spdlog.h"
#include "spdlog/fmt/ostr.h"

#include <map>

#define AL_ASSERT_MESSAGE_BOX (!AL_DIST && AL_PLATFORM_WINDOWS)

#if AL_ASSERT_MESSAGE_BOX
	#ifdef AL_PLATFORM_WINDOWS
		#include <Windows.h>
	#endif
#endif

namespace Almond {

	class Log
	{
	public:
		enum class Type : uint8_t
		{
			Core = 0, Client = 1
		};
		enum class Level : uint8_t
		{
			Trace = 0, Info, Warn, Error, Fatal
		};
		struct TagDetails
		{
			bool Enabled = true;
			Level LevelFilter = Level::Trace;
		};

	public:
		static void Init();
		static void Shutdown();

		inline static std::shared_ptr<spdlog::logger>& GetCoreLogger() { return s_CoreLogger; }
		inline static std::shared_ptr<spdlog::logger>& GetClientLogger() { return s_ClientLogger; }
		inline static std::shared_ptr<spdlog::logger>& GetEditorConsoleLogger() { return s_EditorConsoleLogger; }

		static bool HasTag(const std::string& tag) { return s_EnabledTags.contains(tag); }
		static std::map<std::string, TagDetails>& EnabledTags() { return s_EnabledTags; }

		template<typename... Args>
		static void PrintMessage(Log::Type type, Log::Level level, std::string_view tag, Args&&... args);

		template<typename... Args>
		static void PrintAssertMessage(Log::Type type, std::string_view prefix, Args&&... args);

	public:
		// Enum utils
		static const char* LevelToString(Level level)
		{
			switch (level)
			{
				case Level::Trace: return "Trace";
				case Level::Info:  return "Info";
				case Level::Warn:  return "Warn";
				case Level::Error: return "Error";
				case Level::Fatal: return "Fatal";
			}
			return "";
		}
		static Level LevelFromString(std::string_view string)
		{
			if (string == "Trace") return Level::Trace;
			if (string == "Info")  return Level::Info;
			if (string == "Warn")  return Level::Warn;
			if (string == "Error") return Level::Error;
			if (string == "Fatal") return Level::Fatal;

			return Level::Trace;
		}

	private:
		static std::shared_ptr<spdlog::logger> s_CoreLogger;
		static std::shared_ptr<spdlog::logger> s_ClientLogger;
		static std::shared_ptr<spdlog::logger> s_EditorConsoleLogger;

		inline static std::map<std::string, TagDetails> s_EnabledTags;
	};

}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Tagged logs (prefer these!)                                                                                      //
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// Core logging
#define AL_CORE_TRACE_TAG(tag, ...) ::Almond::Log::PrintMessage(::Almond::Log::Type::Core, ::Almond::Log::Level::Trace, tag, __VA_ARGS__)
#define AL_CORE_INFO_TAG(tag, ...)  ::Almond::Log::PrintMessage(::Almond::Log::Type::Core, ::Almond::Log::Level::Info, tag, __VA_ARGS__)
#define AL_CORE_WARN_TAG(tag, ...)  ::Almond::Log::PrintMessage(::Almond::Log::Type::Core, ::Almond::Log::Level::Warn, tag, __VA_ARGS__)
#define AL_CORE_ERROR_TAG(tag, ...) ::Almond::Log::PrintMessage(::Almond::Log::Type::Core, ::Almond::Log::Level::Error, tag, __VA_ARGS__)
#define AL_CORE_FATAL_TAG(tag, ...) ::Almond::Log::PrintMessage(::Almond::Log::Type::Core, ::Almond::Log::Level::Fatal, tag, __VA_ARGS__)

// Client logging
#define AL_TRACE_TAG(tag, ...) ::Almond::Log::PrintMessage(::Almond::Log::Type::Client, ::Almond::Log::Level::Trace, tag, __VA_ARGS__)
#define AL_INFO_TAG(tag, ...)  ::Almond::Log::PrintMessage(::Almond::Log::Type::Client, ::Almond::Log::Level::Info, tag, __VA_ARGS__)
#define AL_WARN_TAG(tag, ...)  ::Almond::Log::PrintMessage(::Almond::Log::Type::Client, ::Almond::Log::Level::Warn, tag, __VA_ARGS__)
#define AL_ERROR_TAG(tag, ...) ::Almond::Log::PrintMessage(::Almond::Log::Type::Client, ::Almond::Log::Level::Error, tag, __VA_ARGS__)
#define AL_FATAL_TAG(tag, ...) ::Almond::Log::PrintMessage(::Almond::Log::Type::Client, ::Almond::Log::Level::Fatal, tag, __VA_ARGS__)

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// Core Logging
#define AL_CORE_TRACE(...)  ::Almond::Log::PrintMessage(::Almond::Log::Type::Core, ::Almond::Log::Level::Trace, "", __VA_ARGS__)
#define AL_CORE_INFO(...)   ::Almond::Log::PrintMessage(::Almond::Log::Type::Core, ::Almond::Log::Level::Info, "", __VA_ARGS__)
#define AL_CORE_WARN(...)   ::Almond::Log::PrintMessage(::Almond::Log::Type::Core, ::Almond::Log::Level::Warn, "", __VA_ARGS__)
#define AL_CORE_ERROR(...)  ::Almond::Log::PrintMessage(::Almond::Log::Type::Core, ::Almond::Log::Level::Error, "", __VA_ARGS__)
#define AL_CORE_FATAL(...)  ::Almond::Log::PrintMessage(::Almond::Log::Type::Core, ::Almond::Log::Level::Fatal, "", __VA_ARGS__)

// Client Logging
#define AL_TRACE(...)   ::Almond::Log::PrintMessage(::Almond::Log::Type::Client, ::Almond::Log::Level::Trace, "", __VA_ARGS__)
#define AL_INFO(...)    ::Almond::Log::PrintMessage(::Almond::Log::Type::Client, ::Almond::Log::Level::Info, "", __VA_ARGS__)
#define AL_WARN(...)    ::Almond::Log::PrintMessage(::Almond::Log::Type::Client, ::Almond::Log::Level::Warn, "", __VA_ARGS__)
#define AL_ERROR(...)   ::Almond::Log::PrintMessage(::Almond::Log::Type::Client, ::Almond::Log::Level::Error, "", __VA_ARGS__)
#define AL_FATAL(...)   ::Almond::Log::PrintMessage(::Almond::Log::Type::Client, ::Almond::Log::Level::Fatal, "", __VA_ARGS__)

// Editor Console Logging Macros
#define AL_CONSOLE_LOG_TRACE(...)   Almond::Log::GetEditorConsoleLogger()->trace(__VA_ARGS__)
#define AL_CONSOLE_LOG_INFO(...)    Almond::Log::GetEditorConsoleLogger()->info(__VA_ARGS__)
#define AL_CONSOLE_LOG_WARN(...)    Almond::Log::GetEditorConsoleLogger()->warn(__VA_ARGS__)
#define AL_CONSOLE_LOG_ERROR(...)   Almond::Log::GetEditorConsoleLogger()->error(__VA_ARGS__)
#define AL_CONSOLE_LOG_FATAL(...)   Almond::Log::GetEditorConsoleLogger()->critical(__VA_ARGS__)






// #define AL_CORE_TRACE_TAG(tag, ...)
// #define AL_CORE_INFO_TAG(tag, ...) 
// #define AL_CORE_WARN_TAG(tag, ...)  
// #define AL_CORE_ERROR_TAG(tag, ...) 
// #define AL_CORE_FATAL_TAG(tag, ...)
//
// // Client logging
// #define AL_TRACE_TAG(tag, ...)
// #define AL_INFO_TAG(tag, ...) 
// #define AL_WARN_TAG(tag, ...) 
// #define AL_ERROR_TAG(tag, ...) 
// #define AL_FATAL_TAG(tag, ...) 
//
// #define AL_CORE_TRACE(...) 
// #define AL_CORE_INFO(...)  
// #define AL_CORE_WARN(...)   
// #define AL_CORE_ERROR(...) 
// #define AL_CORE_FATAL(...)  
//
// #define AL_TRACE(...)  
// #define AL_INFO(...)    
// #define AL_WARN(...)   
// #define AL_ERROR(...)  
// #define AL_FATAL(...)   
//
// #define AL_CONSOLE_LOG_TRACE(...)  
// #define AL_CONSOLE_LOG_INFO(...)    
// #define AL_CONSOLE_LOG_WARN(...)    
// #define AL_CONSOLE_LOG_ERROR(...)   
// #define AL_CONSOLE_LOG_FATAL(...)  






namespace Almond
{
	template<typename... Args>
	void Log::PrintMessage(Log::Type type, Log::Level level, std::string_view tag, Args&&... args)
	{
		const auto detail = s_EnabledTags[std::string(tag)];
		if (detail.Enabled && detail.LevelFilter <= level)
		{
			const auto logger = (type == Type::Core) ? GetCoreLogger() : GetClientLogger();
			std::string logString = tag.empty() ? "{0}{1}" : "[{0}] {1}";
			switch (level)
			{
				case Level::Trace:
				{
					logger->trace(logString, tag, fmt::format(std::forward<Args>(args)...));
					break;
				}
				case Level::Info:
				{
					logger->info(logString, tag, fmt::format(std::forward<Args>(args)...));
					break;
				}
				case Level::Warn:
				{
					logger->warn(logString, tag, fmt::format(std::forward<Args>(args)...));
					break;
				}
				case Level::Error:
				{
					logger->error(logString, tag, fmt::format(std::forward<Args>(args)...));
					break;
				}
				case Level::Fatal:
				{
					logger->critical(logString, tag, fmt::format(std::forward<Args>(args)...));
					break;
				}
			}
		}
	}


	template<typename... Args>
	void Log::PrintAssertMessage(Log::Type type, std::string_view prefix, Args&&... args)
	{
		const auto logger = (type == Type::Core) ? GetCoreLogger() : GetClientLogger();
		logger->error("{0}: {1}", prefix, fmt::format(std::forward<Args>(args)...));

#if AL_ASSERT_MESSAGE_BOX
		const std::string message = fmt::format(std::forward<Args>(args)...);
		MessageBoxA(nullptr, message.c_str(), "Almond Assert", MB_OK | MB_ICONERROR);
#endif
	}

	template<>
	inline void Log::PrintAssertMessage(Log::Type type, std::string_view prefix)
	{
		const auto logger = (type == Type::Core) ? GetCoreLogger() : GetClientLogger();
		logger->error("{0}", prefix);
#if AL_ASSERT_MESSAGE_BOX
		MessageBoxA(nullptr, "No message :(", "Almond Assert", MB_OK | MB_ICONERROR);
#endif
	}
}
