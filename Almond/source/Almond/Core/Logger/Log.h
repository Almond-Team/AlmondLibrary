#pragma once

#define GLM_ENABLE_EXPERIMENTAL
#include "glm/gtx/string_cast.hpp"

// This ignores all warnings raised inside External headers
#pragma warning(push, 0)
#include <spdlog/spdlog.h>
#pragma warning(pop)

namespace Almond
{
	class Log
	{
	public:
		static void Init();

		static Ref<spdlog::logger>& GetCoreLogger() { return s_CoreLogger; }
		static Ref<spdlog::logger>& GetClientLogger() { return s_ClientLogger; }
	private:
		static Ref<spdlog::logger> s_CoreLogger;
		static Ref<spdlog::logger> s_ClientLogger;
	};
}

template<typename OStream, glm::length_t L, typename T, glm::qualifier Q>
OStream& operator<<(OStream& os, const glm::vec<L, T, Q>& vector)
{
	return os << glm::to_string(vector);
}

template<typename OStream, glm::length_t C, glm::length_t R, typename T, glm::qualifier Q>
OStream& operator<<(OStream& os, const glm::mat<C, R, T, Q>& matrix)
{
	return os << glm::to_string(matrix);
}

template<typename OStream, typename T, glm::qualifier Q>
OStream& operator<<(OStream& os, glm::qua<T, Q> quaternion)
{
	return os << glm::to_string(quaternion);
}


// Core log macros
#define AL_CORE_TRACE(...)    ::Almond::Log::GetCoreLogger()->trace(__VA_ARGS__)
#define AL_CORE_INFO(...)     ::Almond::Log::GetCoreLogger()->info(__VA_ARGS__)
#define AL_CORE_WARN(...)     ::Almond::Log::GetCoreLogger()->warn(__VA_ARGS__)
#define AL_CORE_ERROR(...)    ::Almond::Log::GetCoreLogger()->error(__VA_ARGS__)
#define AL_CORE_CRITICAL(...) ::Almond::Log::GetCoreLogger()->critical(__VA_ARGS__)

// Client log macros
#define AL_TRACE(...)         ::Almond::Log::GetClientLogger()->trace(__VA_ARGS__)
#define AL_INFO(...)          ::Almond::Log::GetClientLogger()->info(__VA_ARGS__)
#define AL_WARN(...)          ::Almond::Log::GetClientLogger()->warn(__VA_ARGS__)
#define AL_ERROR(...)         ::Almond::Log::GetClientLogger()->error(__VA_ARGS__)
#define AL_CRITICAL(...)      ::Almond::Log::GetClientLogger()->critical(__VA_ARGS__)
