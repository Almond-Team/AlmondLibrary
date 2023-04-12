#include "LauncherLayer.h"

#include <Almond/ImGui/UICore.h>
#include <Almond/Utils/StringUtils.h>

#include "imgui_internal.h"
#include "Almond/Utils/FileSystem.h"

namespace Almond
{
#define MAX_LIBRARY_NAME_LENGTH 255
#define MAX_LIBRARY_FILEPATH_LENGTH 512

	static char* s_LibraryNameBuffer = new char[MAX_LIBRARY_NAME_LENGTH];
	static char* s_LibraryFilePathBuffer = new char[MAX_LIBRARY_FILEPATH_LENGTH];

	static std::string GetDateTimeString(const time_t& input_time, const std::locale& loc, char fmt)
	{
		const std::time_put<char>& tmput = std::use_facet <std::time_put<char> >(loc);

		std::stringstream s;
		s.imbue(loc);

		const tm* time = localtime(&input_time);
		tmput.put(s, s, ' ', time, fmt);

		return s.str();
	}

	static std::string FormatDateAndTime(time_t dateTime) { return GetDateTimeString(dateTime, std::locale(""), 'R') + " " + GetDateTimeString(dateTime, std::locale(""), 'x'); }

	LauncherLayer::LauncherLayer(LauncherProperties properties)
		: m_Properties(std::move(properties)), m_HoveredLibraryID(0)
	{
		memset(s_LibraryNameBuffer, 0, MAX_LIBRARY_NAME_LENGTH);
		memset(s_LibraryFilePathBuffer, 0, MAX_LIBRARY_FILEPATH_LENGTH);
	}

	LauncherLayer::~LauncherLayer()
	{
	}

	void LauncherLayer::OnAttach()
	{
		const std::string path = "Resources/Editor/Almond.png";
		m_AlmondLogoTexture = Texture2D::Create(TextureSpecification(), path);
	}

	void LauncherLayer::OnDetach()
	{
		delete[] s_LibraryNameBuffer;
		delete[] s_LibraryFilePathBuffer;
	}

	void LauncherLayer::OnImGuiRender()
	{
		ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
		ImGuiViewport* viewport = ImGui::GetMainViewport();
		ImGui::SetNextWindowPos(viewport->Pos);
		ImGui::SetNextWindowSize(viewport->Size);
		ImGui::SetNextWindowViewport(viewport->ID);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
		window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

		ImGui::Begin("Launcher", nullptr, window_flags);

		ImGuiIO& io = ImGui::GetIO();
		auto boldFont = io.Fonts->Fonts[0];
		auto largeFont = io.Fonts->Fonts[1];

		ImGui::PopStyleVar(2);

		// Almond Install Folder Prompt
		{
			if ((m_Properties.InstallPath.empty() || !FileSystem::Exists(m_Properties.InstallPath)) && !ImGui::IsPopupOpen("Select Almond Install"))
			{
				ImGui::OpenPopup("Select Almond Install");
				m_Properties.InstallPath.reserve(MAX_LIBRARY_FILEPATH_LENGTH);
			}

			ImVec2 center = ImGui::GetMainViewport()->GetCenter();
			ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
			ImGui::SetNextWindowSize(ImVec2(700, 0));
			if (ImGui::BeginPopupModal("Select Almond Install", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize))
			{
				ImGui::PushFont(boldFont);
				ImGui::TextUnformatted("Failed to find an appropiate Almond installation!");
				ImGui::PopFont();

				ImGui::TextWrapped("Please select the root folder for the Almond version you want to use (E.g C:/Dev/AlmondLibrary).You should be able to find a file called premake5.lua in the root folder. The install you select will be used when creating new libraries.");

				ImGui::Dummy(ImVec2(0, 8));

				ImVec2 label_size = ImGui::CalcTextSize("...", nullptr, true);
				auto& style = ImGui::GetStyle();
				ImVec2 button_size = ImGui::CalcItemSize(ImVec2(0, 0), label_size.x + style.FramePadding.x * 2.0f, label_size.y + style.FramePadding.y * 2.0f);

				ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 10));
				ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4, 6));
				ImGui::SetNextItemWidth(700 - button_size.x - style.FramePadding.x * 2.0f - style.ItemInnerSpacing.x - 1);
				ImGui::InputTextWithHint("##almond_install_location", "C:/Dev/AlmondLibrary/", m_Properties.InstallPath.data(), MAX_LIBRARY_FILEPATH_LENGTH, ImGuiInputTextFlags_ReadOnly);
				ImGui::SameLine();
				if (ImGui::Button("..."))
				{
					std::string result = FileSystem::OpenFolderDialog().string();
					m_Properties.InstallPath.assign(result);
				}

				if (ImGui::Button("Confirm"))
				{
					bool success = FileSystem::SetEnvironmentVariable("ALMOND_DIR", m_Properties.InstallPath);
					AL_CORE_ASSERT(success, "Failed to set Environment Variable!")
					ImGui::CloseCurrentPopup();
				}

				ImGui::PopStyleVar(2);

				ImGui::EndPopup();
			}
		}

		ImGui::Columns(2);
		ImGui::SetColumnWidth(0, viewport->WorkSize.x / 1.5f);

		static std::string s_LibraryToOpen{};

		bool showNewLibraryPopup = false;
		bool serializePreferences = false;

		// Info Area
		ImGui::BeginChild("info_area");
		{
			float columnWidth = ImGui::GetColumnWidth();
			float columnCenterX = columnWidth / 2.0f;
			float imageSize = 160.0f;

			ImGui::SetCursorPosY(-40.0f);
			UI::Image(m_AlmondLogoTexture, ImVec2(imageSize, imageSize));

			ImGui::Separator();
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + imageSize / 3.0f);

			ImGui::BeginChild("RecentLibraries");

			float libraryButtonWidth = columnWidth - 60.0f;
			ImGui::SetCursorPosX(20.0f);
			ImGui::BeginGroup();

			bool anyFrameHovered = false;

			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(20, 5));
			auto& recentLibraries = m_Properties.UserPreferences->RecentLibraries;
			for (auto it = recentLibraries.begin(); it != recentLibraries.end(); ++it)
			{
				time_t lastOpened = it->first;
				auto& recentLibrary = it->second;

				// Custom button rendering to allow for multiple text elements inside a button
				std::string fullID = "Library_" + recentLibrary.FilePath;
				ImGuiID id = ImGui::GetID(fullID.c_str());

				bool changedColor = false;
				if (id == m_HoveredLibraryID)
				{
					ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered));
					changedColor = true;
				}

				ImGui::BeginChildFrame(id, ImVec2(libraryButtonWidth, 50));
				{
					float leftEdge = ImGui::GetCursorPosX();

					ImGui::PushFont(boldFont);
					ImGui::TextUnformatted(recentLibrary.Name.c_str());
					ImGui::PopFont();

					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.85f, 0.85f, 0.85f, 1.0f));
					ImGui::TextUnformatted(recentLibrary.FilePath.c_str());

					float prevX = ImGui::GetCursorPosX();
					ImGui::SameLine();
					std::string lastOpenedString = FormatDateAndTime(lastOpened);
					ImGui::SetCursorPosX(leftEdge + libraryButtonWidth - ImGui::CalcTextSize(lastOpenedString.c_str()).x - ImGui::GetStyle().FramePadding.x * 1.5f);
					ImGui::TextUnformatted(lastOpenedString.c_str());
					ImGui::PopStyleColor();

					ImGui::SetCursorPosX(prevX);

					if (ImGui::IsWindowHovered())
					{
						anyFrameHovered = true;
						m_HoveredLibraryID = id;

						if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
						{
							s_LibraryToOpen = recentLibrary.FilePath;
							recentLibrary.LastOpened = time(nullptr);
						}
					}

					if (ImGui::BeginPopupContextWindow("library_context_window"))
					{
						bool isStartupLibrary = m_Properties.UserPreferences->StartupLibrary == recentLibrary.FilePath;
						if (ImGui::MenuItem("Set Startup Library", nullptr, &isStartupLibrary))
						{
							m_Properties.UserPreferences->StartupLibrary = isStartupLibrary ? recentLibrary.FilePath : "";
							serializePreferences = true;
						}

						if (ImGui::MenuItem("Remove From List"))
						{
							if (isStartupLibrary)
							{
								m_Properties.UserPreferences->StartupLibrary = "";
							}
							it = recentLibraries.erase(it);
						}

						ImGui::EndPopup();
					}
				}
				ImGui::EndChildFrame();

				if (changedColor)
					ImGui::PopStyleColor();
			}
			ImGui::PopStyleVar();

			if (!anyFrameHovered)
			{
				m_HoveredLibraryID = 0;
			}

			ImGui::EndGroup();
			ImGui::EndChild();
		}
		ImGui::EndChild();

		ImGui::NextColumn();

		ImGui::BeginChild("general_area");
		{
			float columnWidth = ImGui::GetColumnWidth();
			float buttonWidth = columnWidth / 1.5f;
			float columnCenterX = columnWidth / 2.0f;

			ImGui::SetCursorPosX(columnCenterX - buttonWidth / 2.0f);
			ImGui::BeginGroup();

			if (ImGui::Button("New Library", ImVec2(buttonWidth, 50)))
			{
				showNewLibraryPopup = true;
			}

			if (ImGui::Button("Open Library...", ImVec2(buttonWidth, 50)))
			{
				std::string result = FileSystem::OpenFileDialog({ { "Almond Library", "allib" } }).string();
				AddLibraryToRecents(result);
				s_LibraryToOpen = result;
			}

			ImGui::EndGroup();
		}
		ImGui::EndChild();

		if (showNewLibraryPopup)
		{
			ImGui::OpenPopup("New Library");
			memset(s_LibraryNameBuffer, 0, MAX_LIBRARY_NAME_LENGTH);
			memset(s_LibraryFilePathBuffer, 0, MAX_LIBRARY_FILEPATH_LENGTH);
			showNewLibraryPopup = false;
		}

		ImVec2 center = ImGui::GetMainViewport()->GetCenter();
		ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		ImGui::SetNextWindowSize(ImVec2{ 700, 325 });
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 20));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 10));
		if (ImGui::BeginPopupModal("New Library", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove))
		{
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 325 / 8);
			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 7));

			ImGui::PushFont(boldFont);
			std::string fullLibraryPath = strlen(s_LibraryFilePathBuffer) > 0 ? std::string(s_LibraryFilePathBuffer) + "/" + std::string(s_LibraryNameBuffer) : "";
			ImGui::Text("Full Library Path: %s", fullLibraryPath.c_str());
			ImGui::PopFont();

			ImGui::SetNextItemWidth(-1);
			ImGui::InputTextWithHint("##new_library_name", "Library Name", s_LibraryNameBuffer, MAX_LIBRARY_NAME_LENGTH);

			ImVec2 label_size = ImGui::CalcTextSize("...", nullptr, true);
			auto& style = ImGui::GetStyle();
			ImVec2 button_size = ImGui::CalcItemSize(ImVec2(0, 0), label_size.x + style.FramePadding.x * 2.0f, label_size.y + style.FramePadding.y * 2.0f);

			ImGui::SetNextItemWidth(600 - button_size.x - style.FramePadding.x * 2.0f - style.ItemInnerSpacing.x - 1);
			ImGui::InputTextWithHint("##new_library_location", "Library Location", s_LibraryFilePathBuffer, MAX_LIBRARY_FILEPATH_LENGTH, ImGuiInputTextFlags_ReadOnly);
			ImGui::SameLine();
			if (ImGui::Button("..."))
			{
				std::string result = FileSystem::OpenFolderDialog().string();
				memcpy(s_LibraryFilePathBuffer, result.data(), result.length());
			}

			ImGui::Separator();

			ImGui::PushFont(boldFont);
			if (ImGui::Button("Create"))
			{
				CreateLibrary(fullLibraryPath);
				ImGui::CloseCurrentPopup();
			}
			ImGui::SameLine();
			if (ImGui::Button("Cancel"))
			{
				ImGui::CloseCurrentPopup();
			}
			ImGui::PopFont();

			ImGui::PopStyleVar();
			ImGui::EndPopup();
		}
		ImGui::PopStyleVar(2);

		ImGui::End();

		if (!s_LibraryToOpen.empty())
		{
			m_Properties.LibraryOpenedCallback(s_LibraryToOpen);
			s_LibraryToOpen = "";
			serializePreferences = true;
		}

		if (serializePreferences)
		{
			UserPreferencesSerializer serializer(m_Properties.UserPreferences);
			serializer.Serialize(m_Properties.UserPreferences->FilePath);
		}
	}

	static void ReplaceToken(std::string& str, const char* token, const std::string& value)
	{
		size_t pos = 0;
		while ((pos = str.find(token, pos)) != std::string::npos)
		{
			str.replace(pos, strlen(token), value);
			pos += strlen(token);
		}
	}

	void LauncherLayer::CreateLibrary(const std::filesystem::path& libraryPath)
	{
		if (!std::filesystem::exists(libraryPath))
		{
			std::filesystem::create_directories(libraryPath);
		}

		std::filesystem::copy(m_Properties.InstallPath + "/AlmondLibrary/Resources/NewLibraryTemplate", libraryPath, std::filesystem::copy_options::recursive);

		{
			// premake5.lua
			std::ifstream stream(libraryPath / "premake5.lua");
			AL_CORE_VERIFY(stream.is_open());
			std::stringstream ss;
			ss << stream.rdbuf();
			stream.close();

			std::string str = ss.str();
			ReplaceToken(str, "$LIBRARY_NAME$", s_LibraryNameBuffer);

			std::ofstream ostream(libraryPath / "premake5.lua");
			ostream << str;
			ostream.close();
		}

		{
			// Library File
			std::ifstream stream(libraryPath / "Library.allib");
			AL_CORE_VERIFY(stream.is_open());
			std::stringstream ss;
			ss << stream.rdbuf();
			stream.close();

			std::string str = ss.str();
			ReplaceToken(str, "$LIBRARY_NAME$", s_LibraryNameBuffer);

			std::ofstream ostream(libraryPath / "Library.allib");
			ostream << str;
			ostream.close();

			std::string newLibraryFileName = std::string(s_LibraryNameBuffer) + ".allib";
			std::filesystem::rename(libraryPath / "Library.allib", libraryPath / newLibraryFileName);
		}

		{
			// VS Library Gen File
			std::ifstream stream(libraryPath / "Win-CreateScriptLibraries.bat");
			AL_CORE_VERIFY(stream.is_open())
			std::stringstream ss;
			ss << stream.rdbuf();
			stream.close();

			std::string str = ss.str();
			ReplaceToken(str, "$LIBRARY_NAME$", s_LibraryNameBuffer);

			std::ofstream ostream(libraryPath / "Win-CreateScriptLibraries.bat");
			ostream << str;
			ostream.close();
		}

		std::filesystem::create_directories(libraryPath / "Assets" / "Audio");
		std::filesystem::create_directories(libraryPath / "Assets" / "Materials");
		std::filesystem::create_directories(libraryPath / "Assets" / "Meshes" / "Source");
		std::filesystem::create_directories(libraryPath / "Assets" / "Scenes");
		std::filesystem::create_directories(libraryPath / "Assets" / "Scripts" / "Source");
		std::filesystem::create_directories(libraryPath / "Assets" / "Textures");

		std::string batchFilePath = libraryPath.string();
		std::ranges::replace(batchFilePath, '/', '\\'); // Only windows
		batchFilePath += "\\Win-CreateScriptLibraries.bat";
		system(batchFilePath.c_str());

		AddLibraryToRecents(libraryPath.string() + "/" + std::string(s_LibraryNameBuffer) + ".allib");
	}

	void LauncherLayer::AddLibraryToRecents(const std::filesystem::path& libraryPath)
	{
		RecentLibrary libraryEntry;
		libraryEntry.Name = Utils::RemoveExtension(libraryPath.filename().string());
		libraryEntry.FilePath = libraryPath.string();
		libraryEntry.LastOpened = time(nullptr);
		m_Properties.UserPreferences->RecentLibraries[libraryEntry.LastOpened] = libraryEntry;

		UserPreferencesSerializer serializer(m_Properties.UserPreferences);
		serializer.Serialize(m_Properties.UserPreferences->FilePath);
	}
}

