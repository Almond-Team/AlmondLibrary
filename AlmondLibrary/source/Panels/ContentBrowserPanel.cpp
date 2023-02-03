#include "alpch.h"
#include "ContentBrowserPanel.h"

#include "Almond/Core/Application.h"
#include "Almond/Editor/AssetEditorPanel.h"
#include "Almond/Editor/ApplicationSettings.h"
#include "Almond/Core/Input.h"
#include "Almond/Audio/Sound.h"
#include "Almond/Editor/NodeGraphEditor/NodeGraphAsset.h"
#include "Almond/Scene/Entity.h"
#include "Almond/Renderer/MaterialAsset.h"
#include "Almond/Utils/StringUtils.h"
#include "Almond/Asset/MeshColliderAsset.h"

<<<<<<< HEAD
#include "Almond/ImGui/CustomTreeNode.h"
#include "Almond/ImGui/ImGuiWidgets.h"
#include "Almond/ImGui/ImGui.h"
=======
#include "Almond/Core/Application.h"
#include "Almond/Editor/AssetEditorPanel.h"
#include "Almond/Editor/ApplicationSettings.h"
#include "Almond/Core/Input.h"
#include "Almond/Audio/Sound.h"
#include "Almond/Editor/NodeGraphEditor/NodeGraphAsset.h"
#include "Almond/Scene/Entity.h"
#include "Almond/Renderer/MaterialAsset.h"
#include "Almond/Utils/StringUtils.h"
#include "Almond/Asset/MeshColliderAsset.h"

#include "Almond/ImGui/CustomTreeNode.h"
#include "Almond/ImGui/ImGuiWidgets.h"
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

#include "Almond/Editor/SelectionManager.h"
#include "Almond/Editor/EditorResources.h"

#include <filesystem>
#include <imgui_internal.h>
#include <ranges>
#include <stack>

namespace Almond {

	ContentBrowserPanel::ContentBrowserPanel()
	{
		s_Instance = this;

		AssetManager::SetAssetChangeCallback(AL_BIND_EVENT_FN(ContentBrowserPanel::OnFileSystemChanged));
		
		m_AssetIconMap[".fbx"] = EditorResources::FBXFileIcon;
		m_AssetIconMap[".obj"] = EditorResources::OBJFileIcon;
		m_AssetIconMap[".wav"] = EditorResources::WAVFileIcon;
		//m_AssetIconMap[".cs"] = EditorResources::CSFileIcon;
		m_AssetIconMap[".png"] = EditorResources::PNGFileIcon;
<<<<<<< HEAD
		m_AssetIconMap[".almaterial"] = EditorResources::MaterialFileIcon;
		m_AssetIconMap[".alscene"] = EditorResources::SceneFileIcon;
=======
		m_AssetIconMap[".material"] = EditorResources::MaterialFileIcon;
		m_AssetIconMap[".almaterial"] = EditorResources::SceneFileIcon;
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
		
		m_AssetIconMap[".ttf"] = EditorResources::FontFileIcon;
		m_AssetIconMap[".ttc"] = m_AssetIconMap.at(".ttf");
		m_AssetIconMap[".otf"] = m_AssetIconMap.at(".ttf");

		memset(m_SearchBuffer, 0, MAX_INPUT_BUFFER_LENGTH);
	}

	AssetHandle ContentBrowserPanel::ProcessDirectory(const std::filesystem::path& directoryPath, const Ref<DirectoryInfo>& parent)
	{
		if (const auto& directory = GetDirectory(directoryPath)) return directory->Handle;

		Ref<DirectoryInfo> directoryInfo = Ref<DirectoryInfo>::Create();
		directoryInfo->Handle = AssetHandle();
		directoryInfo->Parent = parent;

		if (directoryPath == m_Library->GetAssetDirectory())
		{
			directoryInfo->FilePath = "";
		}
		else
		{
			directoryInfo->FilePath = std::filesystem::relative(directoryPath, m_Library->GetAssetDirectory());
		}

<<<<<<< HEAD
		for (const auto& entry : std::filesystem::directory_iterator(directoryPath))
=======
		for (auto entry : std::filesystem::directory_iterator(directoryPath))
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
		{
			if (entry.is_directory())
			{
				AssetHandle subdirHandle = ProcessDirectory(entry.path(), directoryInfo);
				directoryInfo->SubDirectories[subdirHandle] = m_Directories[subdirHandle];
				continue;
			}
			
			auto metadata = AssetManager::GetMetadata(std::filesystem::relative(entry.path(), m_Library->GetAssetDirectory()));
			if (!metadata.IsValid())
			{
				if (AssetManager::GetAssetTypeFromPath(entry.path()) == AssetType::None) continue;

				metadata.Handle = AssetManager::ImportAsset(entry.path());
			}

			// Failed to import
			if (!metadata.IsValid()) continue;

			directoryInfo->Assets.push_back(metadata.Handle);
		}

		m_Directories[directoryInfo->Handle] = directoryInfo;
		return directoryInfo->Handle;
	}

	void ContentBrowserPanel::ChangeDirectory(Ref<DirectoryInfo>& directory)
	{
		if (!directory) return;

		m_UpdateNavigationPath = true;

		m_CurrentItems.Items.clear();

		if (strlen(m_SearchBuffer) == 0)
		{
			for (auto& subdir : directory->SubDirectories | std::views::values)
			{
<<<<<<< HEAD
				m_CurrentItems.Items.emplace_back(Ref<ContentBrowserDirectory>::Create(subdir));
=======
				m_CurrentItems.Items.push_back(Ref<ContentBrowserDirectory>::Create(subdir));
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			}

			std::vector<AssetHandle> invalidAssets;
			for (const auto assetHandle : directory->Assets)
			{
				AssetMetadata metadata = AssetManager::GetMetadata(assetHandle);
				if (metadata.IsValid())
				{
<<<<<<< HEAD
					m_CurrentItems.Items.emplace_back(Ref<ContentBrowserAsset>::Create(metadata, m_AssetIconMap.contains(metadata.FilePath.extension().string()) ? m_AssetIconMap[metadata.FilePath.extension().string()] : EditorResources::FileIcon));
=======
					m_CurrentItems.Items.push_back(Ref<ContentBrowserAsset>::Create(metadata, m_AssetIconMap.contains(metadata.FilePath.extension().string()) ? m_AssetIconMap[metadata.FilePath.extension().string()] : EditorResources::FileIcon));
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
				}
			}
		}
		else
		{
			m_CurrentItems = Search(m_SearchBuffer, directory);
		}

		SortItemList();

		m_PreviousDirectory = directory;
		m_CurrentDirectory = directory;

		ClearSelections();
	}

	void ContentBrowserPanel::OnBrowseBack()
	{
		m_NextDirectory = m_CurrentDirectory;
		m_PreviousDirectory = m_CurrentDirectory->Parent;
		ChangeDirectory(m_PreviousDirectory);
	}

	void ContentBrowserPanel::OnBrowseForward()
	{
		ChangeDirectory(m_NextDirectory);
	}

	static float s_Padding = 2.0f;
	static bool s_OpenDeletePopup = false;
	
	void ContentBrowserPanel::OnImGuiRender(bool& isOpen)
	{
		ImGui::Begin("Content Browser", &isOpen, ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoScrollbar);

		m_IsContentBrowserHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows);
		m_IsContentBrowserFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);

		{
			UI::ScopedStyle spacing(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));
			UI::ScopedStyle padding(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 4.0f));

			UI::ScopedStyle cellPadding(ImGuiStyleVar_CellPadding, ImVec2(10.0f, 2.0f));

			constexpr ImGuiTableFlags tableFlags = ImGuiTableFlags_Resizable
									   | ImGuiTableFlags_SizingFixedFit
									   | ImGuiTableFlags_BordersInnerV;

			UI::PushID();
			if (ImGui::BeginTable(UI::GenerateID(), 2, tableFlags, ImVec2(0.0f, 0.0f)))
			{
				ImGui::TableSetupColumn("Outliner", 0, 300.0f);
				ImGui::TableSetupColumn("Directory Structure", ImGuiTableColumnFlags_WidthStretch);

				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);

				// Content Outliner

				ImGui::BeginChild("##folders_common");
				{
					if (ImGui::CollapsingHeader("Content", nullptr, ImGuiTreeNodeFlags_DefaultOpen))
					{
						UI::ScopedStyle spacing(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
						UI::ScopedColorStack itemBg(ImGuiCol_Header, IM_COL32_DISABLE, ImGuiCol_HeaderActive, IM_COL32_DISABLE);

						if (m_BaseDirectory)
						{
							// TODO(Yan): can we not sort this every frame?
							std::vector<Ref<DirectoryInfo>> directories;
							directories.reserve(m_BaseDirectory->SubDirectories.size());
							for (auto& directory : m_BaseDirectory->SubDirectories | std::views::values)
							{
								directories.emplace_back(directory);
							}

							std::ranges::sort(directories, [](const auto& a, const auto& b)
							{
								return a->FilePath.stem().string() < b->FilePath.stem().string();
							});
	
							for (auto& directory : directories)
							{
								RenderDirectoryHierarchy(directory);
							}
						}
					}
					// Draw side shadow
					const ImRect windowRect = UI::RectExpanded(ImGui::GetCurrentWindow()->Rect(), 0.0f, 10.0f);
					ImGui::PushClipRect(windowRect.Min, windowRect.Max, false);
					UI::DrawShadowInner(EditorResources::ShadowTexture, 20.0f, windowRect, 1.0f, windowRect.GetHeight() / 4.0f, false, true, false, false);
					ImGui::PopClipRect();
				}
				ImGui::EndChild();


				ImGui::TableSetColumnIndex(1);

				// Directory Content

				constexpr float topBarHeight = 26.0f;
				constexpr float bottomBarHeight = 32.0f;
				ImGui::BeginChild("##directory_structure", ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetWindowHeight() - topBarHeight - bottomBarHeight));
				{
					ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
					RenderTopBar(topBarHeight);
					ImGui::PopStyleVar();

					ImGui::Separator();

					ImGui::BeginChild("Scrolling");
					{
						ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
						ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.3f, 0.3f, 0.35f));

						ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 4.0f));
<<<<<<< HEAD
						if (ImGui::BeginPopupContextWindow(nullptr, 1, false))
=======
						if (ImGui::BeginPopupContextWindow(0, 1, false))
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
						{
							if (ImGui::BeginMenu("New"))
							{
								if (ImGui::MenuItem("Folder"))
								{
									// NOTE(Peter): For some reason creating new directories through code doesn't trigger a file system change?
									if (FileSystem::CreateDirectory(Library::GetAssetDirectory() / m_CurrentDirectory->FilePath / "New Folder"))
									{
										Refresh();
										const auto& directoryInfo = GetDirectory(m_CurrentDirectory->FilePath / "New Folder");
										const size_t index = m_CurrentItems.FindItem(directoryInfo->Handle);
										if (index != ContentBrowserItemList::InvalidItem)
										{
											m_CurrentItems[index]->StartRenaming();
										}
									}
								}

								if (ImGui::MenuItem("Scene"))
								{
									CreateAsset<Scene>("New Scene.alscene");
								}

								if (ImGui::MenuItem("Material"))
								{
									CreateAsset<MaterialAsset>("New Material.almaterial");
								}

								if (ImGui::MenuItem("Physics Material"))
								{
									CreateAsset<PhysicsMaterial>("New Physics Material.hpm", 0.6f, 0.6f, 0.0f);
								}

								if (ImGui::MenuItem("Sound Config"))
								{
									CreateAsset<SoundConfig>("New Sound Config.alsoundc");
								}

								if (ImGui::MenuItem("Mesh Collider"))
								{
									CreateAsset<MeshColliderAsset>("New Mesh Collider.hmc");
								}

								if (ImGui::MenuItem("SoundGraph Sound"))
								{
									CreateAsset<SoundGraphAsset>("New SoundGraph Sound.sound_graph");
								}

								ImGui::EndMenu();
							}

							if (ImGui::MenuItem("Import"))
							{
								if (const std::filesystem::path filepath = FileSystem::OpenFileDialog(); !filepath.empty())
								{
									FileSystem::CopyFile(filepath, Library::GetAssetDirectory() / m_CurrentDirectory->FilePath);
									Refresh();
								}
							}

							if (ImGui::MenuItem("Refresh"))
							{
								Refresh();
							}

							if (ImGui::MenuItem("Copy", "Ctrl+C", nullptr, SelectionManager::GetSelectionCount(SelectionContext::ContentBrowser) > 0))
							{
								m_CopiedAssets.CopyFrom(SelectionManager::GetSelections(SelectionContext::ContentBrowser));
							}

							if (ImGui::MenuItem("Paste", "Ctrl+V", nullptr, m_CopiedAssets.SelectionCount() > 0))
							{
								PasteCopiedAssets();
							}

							if (ImGui::MenuItem("Duplicate", "Ctrl+D", nullptr, SelectionManager::GetSelectionCount(SelectionContext::ContentBrowser) > 0))
							{
								m_CopiedAssets.CopyFrom(SelectionManager::GetSelections(SelectionContext::ContentBrowser));
								PasteCopiedAssets();
							}

							ImGui::Separator();

							if (ImGui::MenuItem("Show in Explorer"))
							{
								FileSystem::OpenDirectoryInExplorer(Library::GetAssetDirectory() / m_CurrentDirectory->FilePath);
							}

							ImGui::EndPopup();
						}
						ImGui::PopStyleVar(); // ItemSpacing

						constexpr float paddingForOutline = 2.0f;
						const float scrollBarrOffset = 20.0f + ImGui::GetStyle().ScrollbarSize;
						const float panelWidth = ImGui::GetContentRegionAvail().x - scrollBarrOffset;
						const float cellSize = ApplicationSettings::Get().ContentBrowserThumbnailSize + s_Padding + paddingForOutline;
						int columnCount = static_cast<int>(panelWidth / cellSize);
						if (columnCount < 1) columnCount = 1;

						{
							constexpr float rowSpacing = 12.0f;
							UI::ScopedStyle spacing(ImGuiStyleVar_ItemSpacing, ImVec2(paddingForOutline, rowSpacing));
							ImGui::Columns(columnCount, nullptr, false);

							UI::ScopedStyle border(ImGuiStyleVar_FrameBorderSize, 0.0f);
							UI::ScopedStyle padding(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
							RenderItems();
						}

						if (ImGui::IsWindowFocused() && !ImGui::IsMouseDragging(ImGuiMouseButton_Left))
						{
							UpdateInput();
						}

						ImGui::PopStyleColor(2);

						RenderDeleteDialogue();
					}
					ImGui::EndChild();
				}
				ImGui::EndChild();

				if (ImGui::BeginDragDropTarget())
				{
					if (const auto data = ImGui::AcceptDragDropPayload("scene_entity_hierarchy"))
					{
						const size_t count = data->DataSize / sizeof(UUID);

						for (size_t i = 0; i < count; i++)
						{
							UUID entityID = *(static_cast<UUID*>(data->Data) + i);
<<<<<<< HEAD
							const Entity entity = m_SceneContext->TryGetEntityWithUUID(entityID);
=======
							Entity entity = m_SceneContext->TryGetEntityWithUUID(entityID);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

							if (!entity)
							{
								AL_CORE_ERROR_TAG("ContentBrowser", "Failed to find Entity with ID {0} in current Scene context!", entityID);
								continue;
							}
						}
					}
					ImGui::EndDragDropTarget();
				}

				RenderBottomBar(bottomBarHeight);

				ImGui::EndTable();
			}
			UI::PopID();
		}
		
		ImGui::End();
	}

	void ContentBrowserPanel::OnEvent(Event& e)
	{
		EventDispatcher dispatcher(e);
		dispatcher.Dispatch<KeyPressedEvent>([this](KeyPressedEvent& event) { return OnKeyPressedEvent(event); });
		dispatcher.Dispatch<MouseButtonPressedEvent>([this](MouseButtonPressedEvent& event) { return OnMouseButtonPressed(event); });
	}

<<<<<<< HEAD
	void ContentBrowserPanel::OnLibraryChanged(const Ref<Library>& library)
	{
		m_Directories.clear();
		m_CurrentItems.Clear();
		m_BaseDirectory = nullptr;
		m_CurrentDirectory = nullptr;
		m_NextDirectory = nullptr;
		m_PreviousDirectory = nullptr;
		SelectionManager::DeselectAll();
		m_BreadCrumbData.clear();

		m_Library = library;

		const AssetHandle baseDirectoryHandle = ProcessDirectory(library->GetAssetDirectory().string(), nullptr);
		m_BaseDirectory = m_Directories[baseDirectoryHandle];
		ChangeDirectory(m_BaseDirectory);
	}

=======
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	static bool s_ActivateSearchWidget = false;
	bool ContentBrowserPanel::OnKeyPressedEvent(KeyPressedEvent& e)
	{
		if (!m_IsContentBrowserFocused) return false;

		bool handled = false;

		if (Input::IsKeyPressed(KeyCode::LeftControl))
		{
			switch (e.GetKeyCode())
			{
				case KeyCode::C:
				{
					m_CopiedAssets.CopyFrom(SelectionManager::GetSelections(SelectionContext::ContentBrowser));
					handled = true;
					break;
				}
				case KeyCode::V:
				{
					PasteCopiedAssets();
					handled = true;
					break;
				}
				case KeyCode::D:
				{
					m_CopiedAssets.CopyFrom(SelectionManager::GetSelections(SelectionContext::ContentBrowser));
					PasteCopiedAssets();
					handled = true;
					break;
				}
				case KeyCode::F:
				{
					s_ActivateSearchWidget = true;
					break;
				}
			}
			
		}

		if (e.GetKeyCode() == KeyCode::Delete && SelectionManager::GetSelectionCount(SelectionContext::ContentBrowser) > 0)
		{
			s_OpenDeletePopup = true;
			handled = true;
		}

		return handled;
	}

	bool ContentBrowserPanel::OnMouseButtonPressed(MouseButtonPressedEvent& e)
	{
<<<<<<< HEAD
		if (!m_IsContentBrowserFocused) return false;
=======
		if (!m_IsContentBrowserFocused)
			return false;
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

		bool handled = false;
		switch (e.GetMouseButton())
		{
			// Back button
			case MouseButton::Button3:
			{
				OnBrowseBack();
				handled = true;
				break;
			}
			// Back button
			case MouseButton::Button4:
			{
				OnBrowseForward();
				handled = true;
				break;
			}
		}
		return handled;
	}

	void ContentBrowserPanel::PasteCopiedAssets()
	{
		if (m_CopiedAssets.SelectionCount() == 0) return;

		auto GetUniquePath = [](const std::filesystem::path& fp)
		{
			int counter = 0;
			auto checkFileName = [&counter, &fp](auto checkFileName) -> std::filesystem::path
			{
				++counter;
				const std::string counterStr = [&counter] {
					if (counter < 10) return "0" + std::to_string(counter);
					return std::to_string(counter);
				}();

				const std::string basePath = Utils::RemoveExtension(fp.string()) + "_" + counterStr + fp.extension().string();
				if (std::filesystem::exists(basePath)) return checkFileName(checkFileName);
				return std::filesystem::path(basePath);
			};

			return checkFileName(checkFileName);
		};

		for (const AssetHandle copiedAsset : m_CopiedAssets)
		{
			const size_t assetIndex = m_CurrentItems.FindItem(copiedAsset);

			if (assetIndex == ContentBrowserItemList::InvalidItem) continue;

			const auto& item = m_CurrentItems[assetIndex];
			auto originalFilePath = Library::GetAssetDirectory();

			if (item->GetType() == ContentBrowserItem::ItemType::Asset)
			{
				originalFilePath /= item.As<ContentBrowserAsset>()->GetAssetInfo().FilePath;
				auto filepath = GetUniquePath(originalFilePath);
				AL_CORE_VERIFY(!std::filesystem::exists(filepath));
				std::filesystem::copy_file(originalFilePath, filepath);
			}
			else
			{
				originalFilePath /= item.As<ContentBrowserDirectory>()->GetDirectoryInfo()->FilePath;
				auto filepath = GetUniquePath(originalFilePath);
				AL_CORE_VERIFY(!std::filesystem::exists(filepath));
				std::filesystem::copy(originalFilePath, filepath, std::filesystem::copy_options::recursive);
			}
		}

		Refresh();
		SelectionManager::DeselectAll();
		m_CopiedAssets.Clear();
	}

	
	Ref<DirectoryInfo> ContentBrowserPanel::GetDirectory(const std::filesystem::path& filepath) const
	{
		if (filepath.string() == "" || filepath.string() == ".") return m_BaseDirectory;

		for (const auto& directory : m_Directories | std::views::values)
		{
			if (directory->FilePath == filepath) return directory;
		}

		return nullptr;
	}

	namespace UI {

		static bool TreeNode(const std::string& id, const std::string& label, ImGuiTreeNodeFlags flags = 0, const Ref<Texture2D>& icon = nullptr)
		{
			ImGuiWindow* window = ImGui::GetCurrentWindow();
			if (window->SkipItems) return false;

			return ImGui::TreeNodeWithIcon(icon, window->GetID(id.c_str()), flags, label.c_str(), nullptr);
		}
	}

	void ContentBrowserPanel::RenderDirectoryHierarchy(Ref<DirectoryInfo>& directory)
	{
		const std::string name = directory->FilePath.filename().string();
		std::string id = name + "_TreeNode";
		const bool previousState = ImGui::TreeNodeBehaviorIsOpen(ImGui::GetID(id.c_str()));

		// ImGui item height hack
		auto* window = ImGui::GetCurrentWindow();
		window->DC.CurrLineSize.y = 20.0f;
		window->DC.CurrLineTextBaseOffset = 3.0f;
		//---------------------------------------------

		const ImRect itemRect = { window->WorkRect.Min.x, window->DC.CursorPos.y,
								  window->WorkRect.Max.x, window->DC.CursorPos.y + window->DC.CurrLineSize.y };

		const bool isItemClicked = [&itemRect, &id]
		{
			if (ImGui::ItemHoverable(itemRect, ImGui::GetID(id.c_str())))
			{
				return ImGui::IsMouseDown(ImGuiMouseButton_Left) || ImGui::IsMouseReleased(ImGuiMouseButton_Left);
			}
			return false;
		}();

		const bool isWindowFocused = ImGui::IsWindowFocused();


		auto fillWithColour = [&](const ImColor& colour)
		{
			const ImU32 bgColour = ImGui::ColorConvertFloat4ToU32(colour);
			ImGui::GetWindowDrawList()->AddRectFilled(itemRect.Min, itemRect.Max, bgColour);
		};

		// Fill with light selection colour if any of the child entities selected
		auto checkIfAnyDescendantSelected = [&](Ref<DirectoryInfo>& directory, auto isAnyDescendantSelected) -> bool
		{
			if (directory->Handle == m_CurrentDirectory->Handle) return true;

			if (!directory->SubDirectories.empty())
			{
				for (auto& childDir : directory->SubDirectories | std::views::values)
				{
					if (isAnyDescendantSelected(childDir, isAnyDescendantSelected)) return true;
				}
			}

			return false;
		};

		const bool isAnyDescendantSelected = checkIfAnyDescendantSelected(directory, checkIfAnyDescendantSelected);
		const bool isActiveDirectory = directory->Handle == m_CurrentDirectory->Handle;

		const ImGuiTreeNodeFlags flags = (isActiveDirectory ? ImGuiTreeNodeFlags_Selected : 0) | ImGuiTreeNodeFlags_SpanFullWidth;
		
		// Fill background
		//----------------
		if (isActiveDirectory || isItemClicked)
		{
			if (isWindowFocused)
			{
				fillWithColour(Colors::Theme::selection);
			}
			else
			{
				const ImColor col = UI::ColorWithMultipliedValue(Colors::Theme::selection, 0.8f);
				fillWithColour(UI::ColorWithMultipliedSaturation(col, 0.7f));
			}

			ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::backgroundDark);
		}
		else if (isAnyDescendantSelected)
		{
			fillWithColour(Colors::Theme::selectionMuted);
		}

		// Tree Node
		//----------

		const bool open = UI::TreeNode(id, name, flags, EditorResources::FolderIcon);
		
		if (isActiveDirectory || isItemClicked)
		{
			ImGui::PopStyleColor();
		}

		// Fixing slight overlap
		UI::ShiftCursorY(3.0f);

		// Create Menu
		//------------
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 4.0f));
		if (ImGui::BeginPopupContextItem())
		{
			if (ImGui::BeginMenu("New"))
			{
				if (ImGui::MenuItem("Folder"))
				{
					if (FileSystem::CreateDirectory(Library::GetAssetDirectory() / directory->FilePath / "New Folder"))
					{
						Refresh();
					}
				}

				if (ImGui::MenuItem("Scene"))
				{
					CreateAssetInDirectory<Scene>("New Scene.alscene", directory);
				}

				if (ImGui::MenuItem("Material"))
				{
					CreateAssetInDirectory<MaterialAsset>("New Material.almaterial", directory);
				}

				if (ImGui::MenuItem("Physics Material"))
				{
					CreateAssetInDirectory<PhysicsMaterial>("New Physics Material.hpm", directory, 0.6f, 0.6f, 0.0f);
				}

				if (ImGui::MenuItem("Sound Config"))
				{
					CreateAssetInDirectory<SoundConfig>("New Sound Config.alsoundc", directory);
				}

				ImGui::EndMenu();
			}

			ImGui::Separator();

			if (ImGui::MenuItem("Show in Explorer"))
			{
				FileSystem::OpenDirectoryInExplorer(Library::GetAssetDirectory() / directory->FilePath);
			}

			ImGui::EndPopup();
		}
		ImGui::PopStyleVar(); // ItemSpacing

		// Draw children
		//--------------

		if (open)
		{
			std::vector<Ref<DirectoryInfo>> directories;
			directories.reserve(m_BaseDirectory->SubDirectories.size());
			for (auto& directory : directory->SubDirectories | std::views::values)
			{
				directories.emplace_back(directory);
			}

			std::ranges::sort(directories, [](const auto& a, const auto& b)
			{
				return a->FilePath.stem().string() < b->FilePath.stem().string();
			});

			for (auto& child : directories)
			{
				RenderDirectoryHierarchy(child);
			}
		}

		UpdateDropArea(directory);

		if (open != previousState && !isActiveDirectory)
		{
			if (!ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.01f))
			{
				ChangeDirectory(directory);
			}
		}

		if (open)
		{
			ImGui::TreePop();
		}
	}

	void ContentBrowserPanel::RenderTopBar(float height)
	{
		ImGui::BeginChild("##top_bar", ImVec2(0, height));
		ImGui::BeginHorizontal("##top_bar", ImGui::GetWindowSize());
		{
			// Navigation buttons
			{
				constexpr float edgeOffset = 4.0f;
				UI::ScopedStyle spacing(ImGuiStyleVar_ItemSpacing, ImVec2(2.0f, 0.0f));

				auto contentBrowserButton = [height](const char* labelId, const Ref<Texture2D>& icon)
				{
					constexpr ImU32 buttonCol = Colors::Theme::backgroundDark;
					const ImU32 buttonColP = UI::ColorWithMultipliedValue(Colors::Theme::backgroundDark, 0.8f);
<<<<<<< HEAD
					UI::ScopedColorStack buttonColors(ImGuiCol_Button, buttonCol,
=======
					UI::ScopedColorStack buttonColours(ImGuiCol_Button, buttonCol,
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
														ImGuiCol_ButtonHovered, buttonCol,
														ImGuiCol_ButtonActive, buttonColP);

					const float iconSize = std::min(24.0f, height);
					constexpr float iconPadding = 3.0f;
					const bool clicked = ImGui::Button(labelId, ImVec2(iconSize, iconSize));
					UI::DrawButtonImage(icon, Colors::Theme::textDarker,
						UI::ColorWithMultipliedValue(Colors::Theme::textDarker, 1.2f),
						UI::ColorWithMultipliedValue(Colors::Theme::textDarker, 0.8f),
						UI::RectExpanded(UI::GetItemRect(), -iconPadding, -iconPadding));
					
					return clicked;
				};

				if (contentBrowserButton("##back", EditorResources::BackIcon))
				{
					OnBrowseBack();
				}
				UI::SetTooltip("Previous directory");

				ImGui::Spring(-1.0f, edgeOffset);

				if (contentBrowserButton("##forward", EditorResources::ForwardIcon))
				{
					OnBrowseForward();
				}
				UI::SetTooltip("Next directory");

				/*ImGui::Spring(-1.0f, edgeOffset * 2.0f);

				if (contenBrowserButton("##refresh", EditorResources::RefreshIcon))
				{
					Refresh();
				}
				UI::SetTooltip("Refresh");*/

				ImGui::Spring(-1.0f, edgeOffset * 2.0f);
			}

			// Search
			{
				UI::ShiftCursorY(2.0f);
				ImGui::SetNextItemWidth(200);

				if (s_ActivateSearchWidget)
				{
					ImGui::SetKeyboardFocusHere();
					s_ActivateSearchWidget = false;
				}

<<<<<<< HEAD
				// TODO: check this!!!!!!
				auto searchString = std::string(m_SearchBuffer);
				if (UI::Widgets::SearchWidget<MAX_INPUT_BUFFER_LENGTH>(searchString))
				{
					*m_SearchBuffer = *searchString.c_str();
=======
				if (UI::Widgets::SearchWidget<MAX_INPUT_BUFFER_LENGTH>(m_SearchBuffer))
				{
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
					if (strlen(m_SearchBuffer) == 0)
					{
						ChangeDirectory(m_CurrentDirectory);
					}
					else
					{
						m_CurrentItems = Search(m_SearchBuffer, m_CurrentDirectory);
						SortItemList();
					}
				}
				UI::ShiftCursorY(-2.0f);
			}

			if (m_UpdateNavigationPath)
			{
				m_BreadCrumbData.clear();

				Ref<DirectoryInfo> current = m_CurrentDirectory;
				while (current && current->Parent != nullptr)
				{
					m_BreadCrumbData.push_back(current);
					current = current->Parent;
				}

				std::ranges::reverse(m_BreadCrumbData);
				m_UpdateNavigationPath = false;
			}

			// Breadcrumbs
			{
				UI::ScopedFont boldFont(ImGui::GetIO().Fonts->Fonts[0]);
<<<<<<< HEAD
				UI::ScopedColor textColor(ImGuiCol_Text, Colors::Theme::textDarker);
=======
				UI::ScopedColor textColour(ImGuiCol_Text, Colors::Theme::textDarker);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

				const std::string& assetsDirectoryName = m_Library->GetConfig().AssetDirectory;
				const ImVec2 textSize = ImGui::CalcTextSize(assetsDirectoryName.c_str());
				const float textPadding = ImGui::GetStyle().FramePadding.y;
				if (ImGui::Selectable(assetsDirectoryName.c_str(), false, 0, ImVec2(textSize.x, textSize.y + textPadding)))
				{
					ChangeDirectory(m_BaseDirectory);
				}
				UpdateDropArea(m_BaseDirectory);

				for (auto& directory : m_BreadCrumbData)
				{
					ImGui::Text("/");

					std::string directoryName = directory->FilePath.filename().string();
					ImVec2 textSize = ImGui::CalcTextSize(directoryName.c_str());
					if (ImGui::Selectable(directoryName.c_str(), false, 0, ImVec2(textSize.x, textSize.y + textPadding)))
					{
						ChangeDirectory(directory);
					}

					UpdateDropArea(directory);
				}
			}

			// Settings button
			ImGui::Spring();
			if (UI::Widgets::OptionsButton())
			{
				ImGui::OpenPopup("ContentBrowserSettings");
			}
			UI::SetTooltip("Content Browser settings");


			if (UI::BeginPopup("ContentBrowserSettings"))
			{
				auto& editorSettings = ApplicationSettings::Get();

				bool saveSettings = ImGui::MenuItem("Show Asset Types", nullptr, &editorSettings.ContentBrowserShowAssetTypes);
				saveSettings |= ImGui::SliderInt("##thumbnail_size", &editorSettings.ContentBrowserThumbnailSize, 96, 512);
				UI::SetTooltip("Thumbnail Size");

				if (saveSettings)
				{
					ApplicationSettingsSerializer::SaveSettings();
				}

				UI::EndPopup();
			}
		}
		ImGui::EndHorizontal();
		ImGui::EndChild();
	}

	std::mutex ContentBrowserPanel::s_LockMutex;
	void ContentBrowserPanel::RenderItems()
	{
		m_IsAnyItemHovered = false;

		// TODO(Peter): This method of handling actions isn't great... It's starting to become spaghetti...
		std::scoped_lock lock(s_LockMutex);
		for (auto& item : m_CurrentItems)
		{
			item->OnRenderBegin();

			CBItemActionResult result = item->OnRender();

			if (result.IsSet(ContentBrowserAction::ClearSelections))
			{
				ClearSelections();
			}

			if (result.IsSet(ContentBrowserAction::Selected) && !SelectionManager::IsSelected(SelectionContext::ContentBrowser, item->GetID()))
			{
				SelectionManager::Select(SelectionContext::ContentBrowser, item->GetID());
			}

			if (result.IsSet(ContentBrowserAction::SelectToHere) && SelectionManager::GetSelectionCount(SelectionContext::ContentBrowser) == 2)
			{
				size_t firstIndex = m_CurrentItems.FindItem(SelectionManager::GetSelection(SelectionContext::ContentBrowser, 0));
				size_t lastIndex = m_CurrentItems.FindItem(item->GetID());

				if (firstIndex > lastIndex)
				{
					const size_t temp = firstIndex;
					firstIndex = lastIndex;
					lastIndex = temp;
				}

				for (size_t i = firstIndex; i <= lastIndex; i++)
				{
					SelectionManager::Select(SelectionContext::ContentBrowser, m_CurrentItems[i]->GetID());
				}
			}

			if (result.IsSet(ContentBrowserAction::StartRenaming))
			{
				item->StartRenaming();
			}

			if (result.IsSet(ContentBrowserAction::Copy))
			{
				m_CopiedAssets.Select(item->GetID());
			}

			if (result.IsSet(ContentBrowserAction::Reload))
			{
				AssetManager::ReloadData(item->GetID());
			}

			if (result.IsSet(ContentBrowserAction::OpenDeleteDialogue))
			{
				s_OpenDeletePopup = true;
			}

			if (result.IsSet(ContentBrowserAction::ShowInExplorer))
			{
				if (item->GetType() == ContentBrowserItem::ItemType::Directory)
				{
					FileSystem::ShowFileInExplorer(m_Library->GetAssetDirectory() / m_CurrentDirectory->FilePath / item->GetName());
				}
				else
				{
					FileSystem::ShowFileInExplorer(AssetManager::GetFileSystemPath(AssetManager::GetMetadata(item->GetID())));
				}
			}

			if (result.IsSet(ContentBrowserAction::OpenExternal))
			{
				if (item->GetType() == ContentBrowserItem::ItemType::Directory)
				{
					FileSystem::OpenExternally(m_Library->GetAssetDirectory() / m_CurrentDirectory->FilePath / item->GetName());
				}
				else
				{
					FileSystem::OpenExternally(AssetManager::GetFileSystemPath(AssetManager::GetMetadata(item->GetID())));
				}
			}

			if (result.IsSet(ContentBrowserAction::Hovered))
			{
				m_IsAnyItemHovered = true;
			}

			item->OnRenderEnd();
			
			if (result.IsSet(ContentBrowserAction::Duplicate))
			{
				m_CopiedAssets.Select(item->GetID());
				PasteCopiedAssets();
				break;
			}

			if (result.IsSet(ContentBrowserAction::Renamed))
			{
				SelectionManager::DeselectAll(SelectionContext::ContentBrowser);
				RefreshWithoutLock();
				SortItemList();

				if (item == nullptr) break;

				SelectionManager::Select(SelectionContext::ContentBrowser, item->GetID());
				break;
			}

			if (result.IsSet(ContentBrowserAction::NavigateToThis))
			{
				SelectionManager::DeselectAll(SelectionContext::ContentBrowser);
				ChangeDirectory(item.As<ContentBrowserDirectory>()->GetDirectoryInfo());
				break;
			}
			
			if (result.IsSet(ContentBrowserAction::Refresh))
			{
				RefreshWithoutLock();
				break;
			}
		}

		// This is a workaround an issue with ImGui: https://github.com/ocornut/imgui/issues/331
		if (s_OpenDeletePopup)
		{
			ImGui::OpenPopup("Delete");
			s_OpenDeletePopup = false;
		}
	}

	void ContentBrowserPanel::RenderBottomBar(float height)
	{
		UI::ScopedStyle childBorderSize(ImGuiStyleVar_ChildBorderSize, 0);
		UI::ScopedStyle frameBorderSize(ImGuiStyleVar_FrameBorderSize, 0);
		UI::ScopedStyle itemSpacing(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
		UI::ScopedStyle framePadding(ImGuiStyleVar_FramePadding, ImVec2(0, 0));

		ImGui::BeginChild("##bottom_bar", ImVec2(0, height));
		ImGui::BeginHorizontal("##bottom_bar");
		{
			const size_t selectionCount = SelectionManager::GetSelectionCount(SelectionContext::ContentBrowser);
			if (selectionCount == 1)
			{
				const AssetHandle firstSelection = SelectionManager::GetSelection(SelectionContext::ContentBrowser, 0);
				const auto& assetMetadata = AssetManager::GetMetadata(firstSelection);

				std::string filepath{};
				if (assetMetadata.IsValid())
				{
					filepath = "Assets/" + assetMetadata.FilePath.string();
				}
				else if (m_Directories.contains(firstSelection))
				{
					filepath = "Assets/" + m_Directories[firstSelection]->FilePath.string();
				}

				std::ranges::replace(filepath, '\\', '/');
				ImGui::TextUnformatted(filepath.c_str());
			}
			else if (selectionCount > 1)
			{
				ImGui::Text("%d items selected", selectionCount);
			}
		}
		ImGui::EndHorizontal();
		ImGui::EndChild();
	}

	void ContentBrowserPanel::Refresh()
	{
		std::lock_guard lock(s_LockMutex);
		RefreshWithoutLock();
	}

	void ContentBrowserPanel::RefreshWithoutLock()
	{
		m_CurrentItems.Clear();
		m_Directories.clear();

		Ref<DirectoryInfo> currentDirectory = m_CurrentDirectory;
		const AssetHandle baseDirectoryHandle = ProcessDirectory(m_Library->GetAssetDirectory().string(), nullptr);
		m_BaseDirectory = m_Directories[baseDirectoryHandle];
		m_CurrentDirectory = GetDirectory(currentDirectory->FilePath);

		if (!m_CurrentDirectory)
		{
			m_CurrentDirectory = m_BaseDirectory; // Our current directory was removed
		}

		ChangeDirectory(m_CurrentDirectory);
	}
	
	void ContentBrowserPanel::UpdateInput()
	{
		if (!m_IsContentBrowserHovered) return;

		if ((!m_IsAnyItemHovered && ImGui::IsMouseDown(ImGuiMouseButton_Left)) || Input::IsKeyPressed(KeyCode::Escape))
		{
			ClearSelections();
		}

		if (Input::IsKeyPressed(KeyCode::F5))
		{
			Refresh();
		}
	}

	void ContentBrowserPanel::ClearSelections()
	{
		for (auto& item : m_CurrentItems)
		{
			SelectionManager::Deselect(SelectionContext::ContentBrowser, item->GetID());

			if (item->IsRenaming())
			{
				item->StopRenaming();
			}
		}
	}

	static bool s_IsDeletingItems = false;
	void ContentBrowserPanel::RenderDeleteDialogue()
	{
		if (ImGui::BeginPopupModal("Delete", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
		{
			if (SelectionManager::GetSelectionCount(SelectionContext::ContentBrowser) == 0)
			{
				ImGui::CloseCurrentPopup();
			}

			ImGui::Text("Are you sure you want to delete %d items?", SelectionManager::GetSelectionCount(SelectionContext::ContentBrowser));

			const float contentRegionWidth = ImGui::GetContentRegionAvail().x;
			constexpr float buttonWidth = 60.0f;

			UI::ShiftCursorX(((contentRegionWidth - (buttonWidth * 2.0f)) / 2.0f) - ImGui::GetStyle().ItemSpacing.x);
			if (ImGui::Button("Yes", ImVec2(buttonWidth, 0.0f)))
			{
				s_IsDeletingItems = true;

				const auto selectedItems = SelectionManager::GetSelections(SelectionContext::ContentBrowser);
				for (const AssetHandle handle : selectedItems)
				{
					const size_t index = m_CurrentItems.FindItem(handle);
					if (index == ContentBrowserItemList::InvalidItem) continue;

					m_CurrentItems[index]->Delete();
					m_CurrentItems.erase(handle);
				}

				for (AssetHandle handle : selectedItems)
				{
					if (m_Directories.contains(handle))
					{
						RemoveDirectory(m_Directories[handle]);
					}
				}

				SelectionManager::DeselectAll(SelectionContext::ContentBrowser);
				Refresh();

				s_IsDeletingItems = false;
				ImGui::CloseCurrentPopup();
			}

			ImGui::SameLine();

			ImGui::SetItemDefaultFocus();
			if (ImGui::Button("No", ImVec2(buttonWidth, 0.0f)))
			{
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}
	}

	void ContentBrowserPanel::RemoveDirectory(Ref<DirectoryInfo>& directory, bool removeFromParent)
	{
		if (directory->Parent && removeFromParent)
		{
			auto& childList = directory->Parent->SubDirectories;
			childList.erase(childList.find(directory->Handle));
		}

		for (auto& subdir : directory->SubDirectories | std::views::values)
		{
			RemoveDirectory(subdir, false);
		}

		directory->SubDirectories.clear();
		directory->Assets.clear();

		m_Directories.erase(m_Directories.find(directory->Handle));
	}

	void ContentBrowserPanel::UpdateDropArea(const Ref<DirectoryInfo>& target)
	{
		if (target->Handle != m_CurrentDirectory->Handle && ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("asset_payload"))
			{
				const uint32_t count = payload->DataSize / sizeof(AssetHandle);

				for (uint32_t i = 0; i < count; i++)
				{
					const AssetHandle assetHandle = *(static_cast<AssetHandle*>(payload->Data) + i);
					const size_t index = m_CurrentItems.FindItem(assetHandle);
					if (index != ContentBrowserItemList::InvalidItem)
					{
						m_CurrentItems[index]->Move(target->FilePath);
						m_CurrentItems.erase(assetHandle);
					}
				}
			}

			ImGui::EndDragDropTarget();
		}
	}

	void ContentBrowserPanel::SortItemList()
	{
		std::ranges::sort(m_CurrentItems, [](const Ref<ContentBrowserItem>& item1, const Ref<ContentBrowserItem>& item2)
		{
			if (item1->GetType() == item2->GetType()) return Utils::ToLower(item1->GetName()) < Utils::ToLower(item2->GetName());

			return static_cast<uint16_t>(item1->GetType()) < static_cast<uint16_t>(item2->GetType());
		});
	}

	ContentBrowserItemList ContentBrowserPanel::Search(const std::string& query, const Ref<DirectoryInfo>& directoryInfo)
	{
		ContentBrowserItemList results;
		const std::string queryLowerCase = Utils::ToLower(query);

		for (const auto& subdir : directoryInfo->SubDirectories | std::views::values)
		{
			std::string subdirName = subdir->FilePath.filename().string();
			if (subdirName.find(queryLowerCase) != std::string::npos)
			{
				results.Items.emplace_back(Ref<ContentBrowserDirectory>::Create(subdir));
			}

			ContentBrowserItemList list = Search(query, subdir);
			results.Items.insert(results.Items.end(), list.Items.begin(), list.Items.end());
		}

		for (auto& assetHandle : directoryInfo->Assets)
		{
			auto& asset = AssetManager::GetMetadata(assetHandle);
			std::string filename = Utils::ToLower(asset.FilePath.filename().string());

			if (filename.find(queryLowerCase) != std::string::npos)
			{
				results.Items.emplace_back(Ref<ContentBrowserAsset>::Create(asset, m_AssetIconMap.contains(asset.FilePath.extension().string()) ? m_AssetIconMap[asset.FilePath.extension().string()] : EditorResources::FileIcon));
			}
		}

		return results;
	}

	void ContentBrowserPanel::OnFileSystemChanged(const std::vector<FileSystemChangedEvent>& events)
	{
		if (s_IsDeletingItems) return;

		Refresh();

		for (const auto& e : events)
		{
			if (e.Action != FileSystemAction::Added) continue;

			AssetHandle handle = 0;

			if (!e.IsDirectory)
			{
				handle = AssetManager::GetAssetHandleFromFilePath(e.FilePath);
			}
			else
			{
				const auto& directoryInfo = GetDirectory(e.FilePath);
				handle = directoryInfo->Handle;
			}

			if (handle == 0) continue;

			const size_t itemIndex = m_CurrentItems.FindItem(handle);

			if (itemIndex == ContentBrowserItemList::InvalidItem) continue;

			auto& item = m_CurrentItems[itemIndex];
			SelectionManager::Select(SelectionContext::ContentBrowser, handle);
			item->StartRenaming();
			break;
		}
	}

	ContentBrowserPanel* ContentBrowserPanel::s_Instance;
}