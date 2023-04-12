#include "alpch.h"
#include "Almond/Utils/FileSystem.h"
#include "Almond/Asset/AssetManager.h"

#include "Almond/Core/Application.h"

#include <GLFW/glfw3.h>

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <Windows.h>
#include <Shlobj.h>

#include <filesystem>
#include <thread>

namespace Almond
{
	std::vector<FileSystem::FileSystemChangedCallbackFn> FileSystem::s_Callbacks;

	static bool s_Watching = false;
	static bool s_IgnoreNextChange = false;
	static HANDLE s_WatcherThread = nullptr;
	static HANDLE s_WatcherEvent = nullptr;
	static std::filesystem::path s_PersistentStoragePath;

	void FileSystem::AddFileSystemChangedCallback(const FileSystemChangedCallbackFn& callback)
	{
		s_Callbacks.push_back(callback);
	}

	void FileSystem::ClearFileSystemChangedCallbacks()
	{
		s_Callbacks.clear();
	}

	void FileSystem::StartWatching()
	{
		DWORD threadId;
		s_Watching = true;
		s_WatcherThread = CreateThread(nullptr, 0, [](_In_ LPVOID) -> DWORD { return Watch(); }, nullptr, 0, &threadId);
		AL_CORE_ASSERT(s_WatcherThread);
		SetThreadDescription(s_WatcherThread, L"Almond FileSystemWatcher");
	}

	void FileSystem::StopWatching()
	{
		if (!s_Watching) return;

		s_Watching = false;
		s_IgnoreNextChange = true;
		//DWORD result = WaitForSingleObject(s_WatcherThread, 5000);
		//if (result == WAIT_TIMEOUT)
		// NOTE(Yan): this is a little annoying, but it's a quick and dirty
		//            way to shutdown the file watching ASAP.

		if (s_WatcherEvent)
		{
			SetEvent(s_WatcherEvent);
			WaitForSingleObject(s_WatcherThread, 5000);
		}
		CloseHandle(s_WatcherThread);
	}

	void FileSystem::SkipNextFileSystemChange()
	{
		s_IgnoreNextChange = true;
	}

	unsigned long FileSystem::Watch()
	{
		const auto assetDirectory = Library::GetActive()->GetAssetDirectory();
		const std::wstring dirStr = assetDirectory.wstring();


		char buf[2048]{};
		DWORD bytesReturned;
		std::filesystem::path filepath;
		BOOL result = TRUE;

		const HANDLE directoryHandle = CreateFile(
			dirStr.c_str(),
			GENERIC_READ | FILE_LIST_DIRECTORY,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			nullptr,
			OPEN_EXISTING,
			FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED,
			nullptr
		);

		if (directoryHandle == INVALID_HANDLE_VALUE)
		{
			AL_CORE_VERIFY(false, "Failed to open directory!");
			return 0;
		}

		OVERLAPPED pollingOverlap;
		pollingOverlap.OffsetHigh = 0;
		pollingOverlap.hEvent = CreateEvent(nullptr, TRUE, FALSE, nullptr);
		s_WatcherEvent = pollingOverlap.hEvent;

		std::vector<FileSystemChangedEvent> eventBatch;
		eventBatch.reserve(10);

		while (s_Watching && result)
		{
			result = ReadDirectoryChangesW(
				directoryHandle,
				&buf,
				sizeof(buf),
				TRUE,
				FILE_NOTIFY_CHANGE_FILE_NAME |
				FILE_NOTIFY_CHANGE_DIR_NAME |
				FILE_NOTIFY_CHANGE_SIZE,
				&bytesReturned,
				&pollingOverlap,
				nullptr
			);

			WaitForSingleObject(pollingOverlap.hEvent, INFINITE);

			if (s_IgnoreNextChange)
			{
				s_IgnoreNextChange = false;
				eventBatch.clear();
				continue;
			}

			FILE_NOTIFY_INFORMATION* pNotify;
			int offset = 0;
			std::wstring oldName;

			do
			{
				pNotify = reinterpret_cast<FILE_NOTIFY_INFORMATION*>(static_cast<char*>(buf) + offset);
				const size_t filenameLength = pNotify->FileNameLength / sizeof(wchar_t);

				FileSystemChangedEvent e;
				e.FilePath = std::filesystem::path(std::wstring(pNotify->FileName, filenameLength));
				e.IsDirectory = IsDirectory(e.FilePath);

				switch (pNotify->Action)
				{
					case FILE_ACTION_ADDED:
					{
						e.Action = FileSystemAction::Added;
						break;
					}
					case FILE_ACTION_REMOVED:
					{
						e.Action = FileSystemAction::Delete;
						break;
					}
					case FILE_ACTION_MODIFIED:
					{
						e.Action = FileSystemAction::Modified;
						break;
					}
					case FILE_ACTION_RENAMED_OLD_NAME:
					{
						oldName = e.FilePath.filename();
						break;
					}
					case FILE_ACTION_RENAMED_NEW_NAME:
					{
						e.OldName = oldName;
						e.Action = FileSystemAction::Rename;
						break;
					}
				}

				// NOTE(Peter): Fix for https://gitlab.com/chernoprojects/Hazel-dev/-/issues/143
				bool hasAddedEvent = false;
				if (e.Action == FileSystemAction::Modified)
				{
					for (const auto& event : eventBatch)
					{
						if (event.FilePath == e.FilePath && event.Action == FileSystemAction::Added)
						{
							hasAddedEvent = true;
						}
					}
				}

				if (pNotify->Action != FILE_ACTION_RENAMED_OLD_NAME && !hasAddedEvent)
				{
					eventBatch.push_back(e);
				}

				offset += pNotify->NextEntryOffset;
			}
			while (pNotify->NextEntryOffset);

			if (!eventBatch.empty())
			{
				for (auto& cb : s_Callbacks) cb(eventBatch);
				eventBatch.clear();
			}
		}

		CloseHandle(directoryHandle);

		return 0;
	}

	bool FileSystem::WriteBytes(const std::filesystem::path& filepath, const Buffer& buffer)
	{
		std::ofstream stream(filepath, std::ios::binary | std::ios::trunc);

		if (!stream)
		{
			stream.close();
			return false;
		}

		stream.write(static_cast<char*>(buffer.Data), buffer.Size);
		stream.close();

		return true;
	}

	Buffer FileSystem::ReadBytes(const std::filesystem::path& filepath)
	{
		Buffer buffer;

		std::ifstream stream(filepath, std::ios::binary | std::ios::ate);
		AL_CORE_ASSERT(stream);

		const auto end = stream.tellg();
		stream.seekg(0, std::ios::beg);
		const auto size = end - stream.tellg();
		AL_CORE_ASSERT(size != 0);

		buffer.Allocate(static_cast<uint32_t>(size));
		stream.read(static_cast<char*>(buffer.Data), buffer.Size);
		stream.close();

		return buffer;
	}

	std::filesystem::path FileSystem::GetPersistentStoragePath()
	{
		if (!s_PersistentStoragePath.empty()) return s_PersistentStoragePath;

		PWSTR roamingFilePath;
		const HRESULT result = SHGetKnownFolderPath(FOLDERID_RoamingAppData, KF_FLAG_DEFAULT, nullptr, &roamingFilePath);
		AL_CORE_VERIFY(result == S_OK);
		s_PersistentStoragePath = roamingFilePath;
		s_PersistentStoragePath /= "Hazelnut";

		if (!std::filesystem::exists(s_PersistentStoragePath))
		{
			std::filesystem::create_directory(s_PersistentStoragePath);
		}

		return s_PersistentStoragePath;
	}

	bool FileSystem::HasEnvironmentVariable(const std::string& key)
	{
		HKEY hKey;
		LSTATUS lOpenStatus = RegOpenKeyExA(HKEY_CURRENT_USER, "Environment", 0, KEY_ALL_ACCESS, &hKey);

		if (lOpenStatus == ERROR_SUCCESS)
		{
			lOpenStatus = RegQueryValueExA(hKey, key.c_str(), nullptr, nullptr, nullptr, nullptr);
			RegCloseKey(hKey);
		}

		return lOpenStatus == ERROR_SUCCESS;
	}

	bool FileSystem::SetEnvironmentVariable(const std::string& key, const std::string& value)
	{
		HKEY hKey;
		const auto keyPath = "Environment";
		DWORD createdNewKey;
		const LSTATUS lOpenStatus = RegCreateKeyExA(HKEY_CURRENT_USER, keyPath, 0, nullptr, REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, nullptr, &hKey, &createdNewKey);
		if (lOpenStatus == ERROR_SUCCESS)
		{
			const LSTATUS lSetStatus = RegSetValueExA(hKey, key.c_str(), 0, REG_SZ, LPBYTE(value.c_str()), value.length() + 1);
			RegCloseKey(hKey);

			if (lSetStatus == ERROR_SUCCESS)
			{
				SendMessageTimeoutA(HWND_BROADCAST, WM_SETTINGCHANGE, 0, reinterpret_cast<LPARAM>("Environment"), SMTO_BLOCK, 100, nullptr);
				return true;
			}
		}

		return false;
	}

	std::string FileSystem::GetEnvironmentVariable(const std::string& key)
	{
		if (const char* value = getenv(key.c_str())) return {value};
		return {};
	}

}
