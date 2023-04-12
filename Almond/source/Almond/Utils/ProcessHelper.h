#pragma once

#include "Almond/Core/UUID.h"

#include <filesystem>

namespace Almond
{
    struct ProcessInfo
    {
        std::filesystem::path FilePath;
        std::filesystem::path WorkingDirectory = "";
        std::string CommandLine = "";
        bool Detached = false;
        bool IncludeFilePathInCommands = true;
    };

    class ProcessHelper
    {
    public:
        static UUID CreateProcess(const ProcessInfo& inProcessInfo);
        static void DestroyProcess(const UUID& inHandle, uint32_t inExitCode = 0);
    };
}
