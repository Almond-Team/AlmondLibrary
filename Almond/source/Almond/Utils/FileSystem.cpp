#include "alpch.h"
#include "FileSystem.h"
#include "StringUtils.h"

#ifdef AL_PLATFORM_LINUX
#include <libgen.h>
#endif

#include <nfd.hpp>

#include <format>

namespace Almond
{
    std::filesystem::path FileSystem::GetWorkingDirectory()
    {
        return std::filesystem::current_path();
    }

    void FileSystem::SetWorkingDirectory(const std::filesystem::path& path)
    {
        current_path(path);
    }

    bool FileSystem::CreateDirectory(const std::filesystem::path& directory)
    {
        return create_directories(directory);
    }

    bool FileSystem::CreateDirectory(const std::string& directory)
    {
        return CreateDirectory(std::filesystem::path(directory));
    }

    bool FileSystem::Move(const std::filesystem::path& oldFilepath, const std::filesystem::path& newFilepath)
    {
        if (Exists(newFilepath))
            return false;

        std::filesystem::rename(oldFilepath, newFilepath);
        return true;
    }

    bool FileSystem::Copy(const std::filesystem::path& oldFilepath, const std::filesystem::path& newFilepath)
    {
        if (Exists(newFilepath))
            return false;

        copy(oldFilepath, newFilepath);
        return true;
    }

    bool FileSystem::MoveFile(const std::filesystem::path& filepath, const std::filesystem::path& dest)
    {
        return Move(filepath, dest / filepath.filename());
    }

    bool FileSystem::CopyFile(const std::filesystem::path& filepath, const std::filesystem::path& dest)
    {
        return Copy(filepath, dest / filepath.filename());
    }

    bool FileSystem::Rename(const std::filesystem::path& oldFilepath, const std::filesystem::path& newFilepath)
    {
        return Move(oldFilepath, newFilepath);
    }

    bool FileSystem::RenameFilename(const std::filesystem::path& oldFilepath, const std::string& newName)
    {
        std::filesystem::path newPath = oldFilepath.parent_path() / std::filesystem::path(
            newName + oldFilepath.extension().string());
        return Rename(oldFilepath, newPath);
    }

    bool FileSystem::Exists(const std::filesystem::path& filepath)
    {
        return exists(filepath);
    }

    bool FileSystem::Exists(const std::string& filepath)
    {
        return exists(std::filesystem::path(filepath));
    }

    bool FileSystem::DeleteFile(const std::filesystem::path& filepath)
    {
        if (!Exists(filepath))
            return false;

        if (is_directory(filepath))
            return remove_all(filepath) > 0;
        return std::filesystem::remove(filepath);
    }

    bool FileSystem::IsDirectory(const std::filesystem::path& filepath)
    {
        return is_directory(filepath);
    }

    FileStatus FileSystem::TryOpenFileAndWait(const std::filesystem::path& filepath, uint64_t waitms)
    {
        FileStatus fileStatus = TryOpenFile(filepath);
        if (fileStatus == FileStatus::Locked)
        {
            using namespace std::chrono_literals;
            std::this_thread::sleep_for(operator""ms(waitms));
            return TryOpenFile(filepath);
        }
        return fileStatus;
    }

    // returns true <=> fileA was last modified more recently than fileB
    bool FileSystem::IsNewer(const std::filesystem::path& fileA, const std::filesystem::path& fileB)
    {
        return last_write_time(fileA) > last_write_time(fileB);
    }

    bool FileSystem::ShowFileInExplorer(const std::filesystem::path& path)
    {
        auto absolutePath = canonical(path);
        if (!Exists(absolutePath))
            return false;

#ifdef AL_PLATFORM_WINDOWS
        std::string cmd = std::format("explorer.exe /select,\"{0}\"", absolutePath.string());
#elif defined(AL_PLATFORM_LINUX)
		std::string cmd = std::format("xdg-open \"{0}\"", dirname(absolutePath.string().data()));
#endif
        system(cmd.c_str());
        return true;
    }

    bool FileSystem::OpenDirectoryInExplorer(const std::filesystem::path& path)
    {
#ifdef AL_PLATFORM_WINDOWS
        auto absolutePath = canonical(path);
        if (!Exists(absolutePath))
            return false;

        ShellExecute(nullptr, L"explore", absolutePath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        return true;
#elif defined(AL_PLATFORM_LINUX)
		return ShowFileInExplorer(path);
#endif
    }

    bool FileSystem::OpenExternally(const std::filesystem::path& path)
    {
        auto absolutePath = canonical(path);
        if (!Exists(absolutePath))
            return false;

#ifdef AL_PLATFORM_WINDOWS
        ShellExecute(nullptr, L"open", absolutePath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        return true;
#elif defined(AL_PLATFORM_LINUX)
		std::string cmd = std::format("xdg-open \"{0}\"", absolutePath.string().data());
		system(cmd.c_str());
		return true;
#endif
    }

    std::filesystem::path FileSystem::GetUniqueFileName(const std::filesystem::path& filepath)
    {
        if (!Exists(filepath))
            return filepath;

        int counter = 0;
        auto checkID = [&counter, filepath](auto checkID) -> std::filesystem::path
        {
            ++counter;
            const std::string counterStr = [&counter]
            {
                if (counter < 10)
                    return "0" + std::to_string(counter);
                return std::to_string(counter);
            }(); // Pad with 0 if < 10;

            std::string newFileName = std::format("{} ({})", Utils::RemoveExtension(filepath.filename().string()),
                                                  counterStr);

            if (filepath.has_extension())
                newFileName = std::format("{}{}", newFileName, filepath.extension().string());

            if (exists(filepath.parent_path() / newFileName))
                return checkID(checkID);
            return filepath.parent_path() / newFileName;
        };

        return checkID(checkID);
    }

    uint64_t FileSystem::GetLastWriteTime(const std::filesystem::path& filepath)
    {
        // It's reasonably common for asset files to be missing,
        // so don't assert here, and don't TryOpenFileAndWait() on a non-existent file.
        // Missing assets may result in filepath being just the asset directory (which does exist)
        // hence check on filename.
        if (filepath.filename().empty() || !FileSystem::Exists(filepath))
        {
            return 0;
        }
        //AL_CORE_ASSERT(FileSystem::Exists(filepath));

        if (TryOpenFileAndWait(filepath) == FileStatus::Success)
        {
            std::filesystem::file_time_type lastWriteTime = last_write_time(filepath);
            return std::chrono::duration_cast<std::chrono::seconds>(lastWriteTime.time_since_epoch()).count();
        }

        AL_CORE_ERROR("FileSystem::GetLastWriteTime - could not open file: {}", filepath.string());
        return 0;
    }

    std::filesystem::path FileSystem::OpenFileDialog(const std::initializer_list<FileDialogFilterItem> inFilters)
    {
        NFD::UniquePath filePath;

        switch (OpenDialog(filePath, reinterpret_cast<const nfdfilteritem_t*>(inFilters.begin()), inFilters.size()))
        {
            case NFD_OKAY: return filePath.get();
            case NFD_CANCEL: return "";
            case NFD_ERROR:
            {
                AL_CORE_VERIFY(false, "NFD-Extended threw an error: {}", NFD::GetError());
                return "";
            }
        }
    }

    std::filesystem::path FileSystem::OpenFolderDialog(const char* initialFolder)
    {
        NFD::UniquePath filePath;
        nfdresult_t result = PickFolder(filePath, initialFolder);

        switch (result)
        {
            case NFD_OKAY: return filePath.get();
            case NFD_CANCEL: return "";
            case NFD_ERROR:
            {
                AL_CORE_VERIFY(false, "NFD-Extended threw an error: {}", NFD::GetError());
                return "";
            }
        }
    }

    std::filesystem::path FileSystem::SaveFileDialog(const std::initializer_list<FileDialogFilterItem> inFilters)
    {
        NFD::UniquePath filePath;

        switch (SaveDialog(filePath, reinterpret_cast<const nfdfilteritem_t*>(inFilters.begin()), inFilters.size()))
        {
            case NFD_OKAY: return filePath.get();
            case NFD_CANCEL: return "";
            case NFD_ERROR:
            {
                AL_CORE_VERIFY(false, "NFD-Extended threw an error: {}", NFD::GetError());
                return "";
            }
        }
    }
}
