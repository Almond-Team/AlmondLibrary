#pragma once

#include "Almond/Core/Logger/Log.h"

#include <assimp/DefaultLogger.hpp>
#include <assimp/LogStream.hpp>

namespace Almond
{
    struct AssimpLogStream : Assimp::LogStream
    {
        static void Initialize()
        {
            if (Assimp::DefaultLogger::isNullLogger())
            {
                Assimp::DefaultLogger::create("", Assimp::Logger::VERBOSE);
                Assimp::DefaultLogger::get()->attachStream(new AssimpLogStream,
                                                           Assimp::Logger::Debugging | Assimp::Logger::Info |
                                                           Assimp::Logger::Warn | Assimp::Logger::Err);
            }
        }

        void write(const char* message) override
        {
            std::string msg(message);
            if (!msg.empty() && msg[msg.length() - 1] == '\n')
            {
                msg.erase(msg.length() - 1);
            }
            if (strncmp(message, "Debug", 5) == 0)
            {
                AL_CORE_TRACE_TAG("Assimp", msg);
            }
            else if (strncmp(message, "Info", 4) == 0)
            {
                AL_CORE_INFO_TAG("Assimp", msg);
            }
            else if (strncmp(message, "Warn", 4) == 0)
            {
                AL_CORE_WARN_TAG("Assimp", msg);
            }
            else
            {
                AL_CORE_ERROR_TAG("Assimp", msg);
            }
        }
    };
}
