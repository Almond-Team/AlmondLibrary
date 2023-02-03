#include "ContentBrowserItem.h"

#include "Panels/ContentBrowserPanel.h"

#include "Almond/Core/Input.h"
#include "Almond/Asset/AssetManager.h"
#include "Almond/Utils/FileSystem.h"
#include "Almond/ImGui/ImGui.h"
#include "Almond/Editor/AssetEditorPanel.h"
#include "Almond/Editor/SelectionManager.h"

#include "Almond/Editor/ApplicationSettings.h"
#include "Almond/Editor/EditorResources.h"

#include "imgui_internal.h"

namespace Almond
{
	static char s_RenameBuffer[MAX_INPUT_BUFFER_LENGTH];

<<<<<<< HEAD
	ContentBrowserItem::ContentBrowserItem(ItemType type, const AssetHandle id, std::string name, const Ref<Texture2D>& icon)
		: m_Type(type), m_ID(id), m_Name(std::move(name)), m_Icon(icon)
=======
	ContentBrowserItem::ContentBrowserItem(ItemType type, AssetHandle id, const std::string& name, const Ref<Texture2D>& icon)
		: m_Type(type), m_ID(id), m_Name(name), m_Icon(icon)
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	{
	}

	void ContentBrowserItem::OnRenderBegin()
	{
		ImGui::PushID(&m_ID);
		ImGui::BeginGroup();
	}

	CBItemActionResult ContentBrowserItem::OnRender()
	{
		CBItemActionResult result;

		const auto& editorSettings = ApplicationSettings::Get();
		const float thumbnailSize = editorSettings.ContentBrowserThumbnailSize;
		const bool displayAssetType = editorSettings.ContentBrowserShowAssetTypes;

		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

		constexpr float edgeOffset = 4.0f;

		const float textLineHeight = ImGui::GetTextLineHeightWithSpacing() * 2.0f + edgeOffset * 2.0f;
		const float infoPanelHeight = std::max(displayAssetType ? thumbnailSize * 0.5f : textLineHeight, textLineHeight);

		const ImVec2 topLeft = ImGui::GetCursorScreenPos();
		const ImVec2 thumbBottomRight = { topLeft.x + thumbnailSize, topLeft.y + thumbnailSize };
		const ImVec2 infoTopLeft = { topLeft.x,				 topLeft.y + thumbnailSize };
		const ImVec2 bottomRight = { topLeft.x + thumbnailSize, topLeft.y + thumbnailSize + infoPanelHeight };

		auto drawShadow = [](const ImVec2& topLeft, const ImVec2& bottomRight, bool directory)
		{
			auto* drawList = ImGui::GetWindowDrawList();
			const ImRect itemRect = UI::RectOffset(ImRect(topLeft, bottomRight), 1.0f, 1.0f);
			drawList->AddRect(itemRect.Min, itemRect.Max, Colors::Theme::propertyField, 6.0f, directory ? 0 : ImDrawFlags_RoundCornersBottom, 2.0f);
		};

		const bool isSelected = SelectionManager::IsSelected(SelectionContext::ContentBrowser, m_ID);

		// Fill background
		//----------------

		if (m_Type != ItemType::Directory)
		{
			auto* drawList = ImGui::GetWindowDrawList();

			// Draw shadow
			drawShadow(topLeft, bottomRight, false);

			// Draw background
			drawList->AddRectFilled(topLeft, thumbBottomRight, Colors::Theme::backgroundDark);
			drawList->AddRectFilled(infoTopLeft, bottomRight, Colors::Theme::groupHeader, 6.0f, ImDrawFlags_RoundCornersBottom);
		}
		else if (ImGui::ItemHoverable(ImRect(topLeft, bottomRight), ImGui::GetID(&m_ID)) || isSelected)
		{
			// If hovered or selected directory

			// Draw shadow
			drawShadow(topLeft, bottomRight, true);

			auto* drawList = ImGui::GetWindowDrawList();
			drawList->AddRectFilled(topLeft, bottomRight, Colors::Theme::groupHeader, 6.0f);
		}


		// Thumbnail
		//==========
		// TODO: replace with actual Asset Thumbnail interface

		ImGui::InvisibleButton("##thumbnailButton", ImVec2{ thumbnailSize, thumbnailSize });
		UI::DrawButtonImage(m_Icon, IM_COL32(255, 255, 255, 225),
			IM_COL32(255, 255, 255, 255),
			IM_COL32(255, 255, 255, 255),
			UI::RectExpanded(UI::GetItemRect(), -6.0f, -6.0f));

		// Info Panel
		//-----------

		auto renamingWidget = [&]
		{
			ImGui::SetKeyboardFocusHere();
			ImGui::InputText("##rename", s_RenameBuffer, MAX_INPUT_BUFFER_LENGTH);

			if (ImGui::IsItemDeactivatedAfterEdit())
			{
				Rename(s_RenameBuffer);
				m_IsRenaming = false;
				result.Set(ContentBrowserAction::Renamed, true);
			}
		};

		UI::ShiftCursor(edgeOffset, edgeOffset);
		if (m_Type == ItemType::Directory)
		{
			ImGui::BeginVertical((std::string("InfoPanel") + m_Name).c_str(), ImVec2(thumbnailSize - edgeOffset * 2.0f, infoPanelHeight - edgeOffset));
			{
				// Centre align directory name
				ImGui::BeginHorizontal(m_Name.c_str(), ImVec2(thumbnailSize - 2.0f, 0.0f));
				ImGui::Spring();
				{
					ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + (thumbnailSize - edgeOffset * 3.0f));
					const float textWidth = std::min(ImGui::CalcTextSize(m_Name.c_str()).x, thumbnailSize);
					if (m_IsRenaming)
					{
						ImGui::SetNextItemWidth(thumbnailSize - edgeOffset * 3.0f);
						renamingWidget();
					}
					else
					{
						ImGui::SetNextItemWidth(textWidth);
						ImGui::Text(m_Name.c_str());
					}
					ImGui::PopTextWrapPos();
				}
				ImGui::Spring();
				ImGui::EndHorizontal();

				ImGui::Spring();
			}
			ImGui::EndVertical();
		}
		else
		{
			ImGui::BeginVertical((std::string("InfoPanel") + m_Name).c_str(), ImVec2(thumbnailSize - edgeOffset * 3.0f, infoPanelHeight - edgeOffset));
			{
				ImGui::BeginHorizontal("label", ImVec2(0.0f, 0.0f));

				ImGui::SuspendLayout();
				ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + (thumbnailSize - edgeOffset * 2.0f));
				if (m_IsRenaming)
				{
					ImGui::SetNextItemWidth(thumbnailSize - edgeOffset * 3.0f);
					renamingWidget();
				}
				else
				{
					ImGui::Text(m_Name.c_str());
				}
				ImGui::PopTextWrapPos();
				ImGui::ResumeLayout();

				ImGui::Spring();
				ImGui::EndHorizontal();
			}
			ImGui::Spring();
			if (displayAssetType)
			{
				ImGui::BeginHorizontal("assetType", ImVec2(0.0f, 0.0f));
				ImGui::Spring();
				{
					const AssetMetadata& metadata = AssetManager::GetMetadata(m_ID);
					const std::string& assetType = Utils::ToUpper(Utils::AssetTypeToString(metadata.Type));
<<<<<<< HEAD
					UI::ScopedColor textColor(ImGuiCol_Text, Colors::Theme::textDarker);
=======
					UI::ScopedColor textColour(ImGuiCol_Text, Colors::Theme::textDarker);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
					ImGui::TextUnformatted(assetType.c_str());
				}
				ImGui::EndHorizontal();

				ImGui::Spring(-1.0f, edgeOffset);
			}
			ImGui::EndVertical();
		}
		UI::ShiftCursor(-edgeOffset, -edgeOffset);

		if (!m_IsRenaming)
		{
			if (Input::IsKeyPressed(KeyCode::F2) && isSelected)
<<<<<<< HEAD
			{
				StartRenaming();
			}
=======
				StartRenaming();
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
		}
		
		ImGui::PopStyleVar(); // ItemSpacing

		// End of the Item Group
		//======================
		ImGui::EndGroup();

		// Draw outline
		//-------------

		if (isSelected || ImGui::IsItemHovered())
		{
			const ImRect itemRect = UI::GetItemRect();
			auto* drawList = ImGui::GetWindowDrawList();

			if (isSelected)
			{
				const bool mouseDown = ImGui::IsMouseDown(ImGuiMouseButton_Left) && ImGui::IsItemHovered();
<<<<<<< HEAD
				const ImColor colTransition = UI::ColorWithMultipliedValue(Colors::Theme::selection, 0.8f);

				drawList->AddRect(itemRect.Min, itemRect.Max,
								  mouseDown ? static_cast<ImU32>(colTransition) : Colors::Theme::selection, 6.0f,
=======
				ImColor colTransition = UI::ColorWithMultipliedValue(Colors::Theme::selection, 0.8f);

				drawList->AddRect(itemRect.Min, itemRect.Max,
								  mouseDown ? colTransition : Colors::Theme::selection, 6.0f,
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
								  m_Type == ItemType::Directory ? 0 : ImDrawFlags_RoundCornersBottom, 1.0f);
			}
			else // isHovered
			{
				if (m_Type != ItemType::Directory)
				{
					drawList->AddRect(itemRect.Min, itemRect.Max,
									  Colors::Theme::muted, 6.0f,
									  ImDrawFlags_RoundCornersBottom, 1.0f);
				}
			}
		}


		// Mouse Events handling
		//======================

		UpdateDrop(result);

		bool dragging = false;
		if (dragging = ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
		{
			m_IsDragging = true;

			const auto& selectionStack = SelectionManager::GetSelections(SelectionContext::ContentBrowser);
			if (!SelectionManager::IsSelected(SelectionContext::ContentBrowser, m_ID))
<<<<<<< HEAD
			{
				result.Set(ContentBrowserAction::ClearSelections, true);
			}

			auto& currentItems = ContentBrowserPanel::Get().GetCurrentItems();

			if (!selectionStack.empty())
			{
				for (const auto& selectedItemHandles : selectionStack)
				{
					const size_t index = currentItems.FindItem(selectedItemHandles);
=======
				result.Set(ContentBrowserAction::ClearSelections, true);

			auto& currentItems = ContentBrowserPanel::Get().GetCurrentItems();

			if (selectionStack.size() > 0)
			{
				for (const auto& selectedItemHandles : selectionStack)
				{
					size_t index = currentItems.FindItem(selectedItemHandles);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
					if (index == ContentBrowserItemList::InvalidItem) continue;

					const auto& item = currentItems[index];
					UI::Image(item->GetIcon(), ImVec2(20, 20));
					ImGui::SameLine();
					const auto& name = item->GetName();
					ImGui::TextUnformatted(name.c_str());
				}

				ImGui::SetDragDropPayload("asset_payload", selectionStack.data(), sizeof(AssetHandle) * selectionStack.size());
			}

			result.Set(ContentBrowserAction::Selected, true);
			ImGui::EndDragDropSource();
		}

		if (ImGui::IsItemHovered())
		{
			result.Set(ContentBrowserAction::Hovered, true);

			if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
			{
				Activate(result);
			}
			else
			{
				const bool action = SelectionManager::GetSelectionCount(SelectionContext::ContentBrowser) > 1 ? ImGui::IsMouseReleased(ImGuiMouseButton_Left) : ImGui::IsMouseClicked(ImGuiMouseButton_Left);
				const bool skipBecauseDragging = m_IsDragging && SelectionManager::IsSelected(SelectionContext::ContentBrowser, m_ID);
				if (action && !skipBecauseDragging)
				{
					result.Set(ContentBrowserAction::Selected, true);

					if (!Input::IsKeyPressed(KeyCode::LeftControl) && !Input::IsKeyPressed(KeyCode::LeftShift))
					{
						result.Set(ContentBrowserAction::ClearSelections, true);
					}

					if (Input::IsKeyPressed(KeyCode::LeftShift))
					{
						result.Set(ContentBrowserAction::SelectToHere, true);
					}
				}
			}
		}

		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 4.0f));
		if (ImGui::BeginPopupContextItem("CBItemContextMenu"))
		{
			result.Set(ContentBrowserAction::Selected, true);

			if (!Input::IsKeyPressed(KeyCode::LeftControl) && !Input::IsKeyPressed(KeyCode::LeftShift))
			{
				result.Set(ContentBrowserAction::ClearSelections, true);
			}

			if (Input::IsKeyPressed(KeyCode::LeftShift))
			{
				result.Set(ContentBrowserAction::SelectToHere, true);
			}

			OnContextMenuOpen(result);
			ImGui::EndPopup();
		}
		ImGui::PopStyleVar();

		m_IsDragging = dragging;

		return result;
	}

	void ContentBrowserItem::OnRenderEnd()
	{
		ImGui::PopID();
		ImGui::NextColumn();
	}

	void ContentBrowserItem::StartRenaming()
	{
		if (m_IsRenaming) return;

		memset(s_RenameBuffer, 0, MAX_INPUT_BUFFER_LENGTH);
		memcpy(s_RenameBuffer, m_Name.c_str(), m_Name.size());
		m_IsRenaming = true;
	}

	void ContentBrowserItem::StopRenaming()
	{
		m_IsRenaming = false;
		memset(s_RenameBuffer, 0, MAX_INPUT_BUFFER_LENGTH);
	}

	void ContentBrowserItem::Rename(const std::string& newName)
	{
		OnRenamed(newName);
	}

	void ContentBrowserItem::OnContextMenuOpen(CBItemActionResult& actionResult)
	{
		if (ImGui::MenuItem("Reload"))
		{
			actionResult.Set(ContentBrowserAction::Reload, true);
		}

		if (ImGui::MenuItem("Rename"))
		{
			actionResult.Set(ContentBrowserAction::StartRenaming, true);
		}

		if (ImGui::MenuItem("Copy"))
		{
			actionResult.Set(ContentBrowserAction::Copy, true);
		}

		if (ImGui::MenuItem("Duplicate"))
		{
			actionResult.Set(ContentBrowserAction::Duplicate, true);
		}

		if (ImGui::MenuItem("Delete"))
		{
			actionResult.Set(ContentBrowserAction::OpenDeleteDialogue, true);
		}

		ImGui::Separator();

		if (ImGui::MenuItem("Show In Explorer"))
		{
			actionResult.Set(ContentBrowserAction::ShowInExplorer, true);
		}
		if (ImGui::MenuItem("Open Externally"))
		{
			actionResult.Set(ContentBrowserAction::OpenExternal, true);
		}

		RenderCustomContextItems();
	}

	ContentBrowserDirectory::ContentBrowserDirectory(const Ref<DirectoryInfo>& directoryInfo)
<<<<<<< HEAD
		: ContentBrowserItem(ItemType::Directory, directoryInfo->Handle, directoryInfo->FilePath.filename().string(), EditorResources::FolderIcon), m_DirectoryInfo(directoryInfo)
=======
		: ContentBrowserItem(ContentBrowserItem::ItemType::Directory, directoryInfo->Handle, directoryInfo->FilePath.filename().string(), EditorResources::FolderIcon), m_DirectoryInfo(directoryInfo)
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	{
	}

	ContentBrowserDirectory::~ContentBrowserDirectory()
	{
	}
	
	void ContentBrowserDirectory::Activate(CBItemActionResult& actionResult)
	{
		actionResult.Set(ContentBrowserAction::NavigateToThis, true);
	}

	void ContentBrowserDirectory::OnRenamed(const std::string& newName)
	{
		auto target = Library::GetActive()->GetAssetDirectory() / m_DirectoryInfo->FilePath;
		const auto destination = Library::GetActive()->GetAssetDirectory() / m_DirectoryInfo->FilePath.parent_path() / newName;

		if (Utils::ToLower(newName) == Utils::ToLower(target.filename().string()))
		{
			const auto tmp = Library::GetActive()->GetAssetDirectory() / m_DirectoryInfo->FilePath.parent_path() / "TempDir";
			FileSystem::Rename(target, tmp);
			target = tmp;
		}

		if (!FileSystem::Rename(target, destination))
		{
			AL_CORE_ERROR("Couldn't rename {0} to {1}!", m_DirectoryInfo->FilePath.filename().string(), newName);
		}
	}

	void ContentBrowserDirectory::UpdateDrop(CBItemActionResult& actionResult)
	{
		if (SelectionManager::IsSelected(SelectionContext::ContentBrowser, m_ID)) return;

		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("asset_payload"))
			{
				auto& currentItems = ContentBrowserPanel::Get().GetCurrentItems();
				const uint32_t count = payload->DataSize / sizeof(AssetHandle);

				for (uint32_t i = 0; i < count; i++)
				{
					const AssetHandle assetHandle = *(static_cast<AssetHandle*>(payload->Data) + i);
					const size_t index = currentItems.FindItem(assetHandle);
					if (index != ContentBrowserItemList::InvalidItem)
					{
						if (currentItems[index]->Move(m_DirectoryInfo->FilePath))
						{
							actionResult.Set(ContentBrowserAction::Refresh, true);
							currentItems.erase(assetHandle);
						}
					}
				}
			}

			ImGui::EndDragDropTarget();
		}
	}

	void ContentBrowserDirectory::Delete()
	{
		if (!FileSystem::DeleteFile(Library::GetActive()->GetAssetDirectory() / m_DirectoryInfo->FilePath))
		{
			AL_CORE_ERROR("Failed to delete folder {0}", m_DirectoryInfo->FilePath);
			return;
		}

		for (const auto asset : m_DirectoryInfo->Assets)
		{
			AssetManager::OnAssetDeleted(asset);
		}
	}

	bool ContentBrowserDirectory::Move(const std::filesystem::path& destination)
	{
		const bool wasMoved = FileSystem::MoveFile(Library::GetActive()->GetAssetDirectory() / m_DirectoryInfo->FilePath, Library::GetActive()->GetAssetDirectory() / destination);
		if (!wasMoved) return false;

		return true;
	}

	ContentBrowserAsset::ContentBrowserAsset(const AssetMetadata& assetInfo, const Ref<Texture2D>& icon)
		: ContentBrowserItem(ItemType::Asset, assetInfo.Handle, assetInfo.FilePath.stem().string(), icon), m_AssetInfo(assetInfo)
	{
	}

	ContentBrowserAsset::~ContentBrowserAsset()
	{

	}

	void ContentBrowserAsset::Delete()
	{
		const auto filepath = AssetManager::GetFileSystemPath(m_AssetInfo);
		const bool deleted = FileSystem::DeleteFile(filepath);
		if (!deleted)
		{
			AL_CORE_ERROR("Couldn't delete {0}", m_AssetInfo.FilePath);
			return;
		}

		auto currentDirectory = ContentBrowserPanel::Get().GetDirectory(m_AssetInfo.FilePath.parent_path());
		std::erase(currentDirectory->Assets, m_AssetInfo.Handle);

		AssetManager::OnAssetDeleted(m_AssetInfo.Handle);
	}

	bool ContentBrowserAsset::Move(const std::filesystem::path& destination)
	{
		const auto filepath = AssetManager::GetFileSystemPath(m_AssetInfo);
		const bool wasMoved = FileSystem::MoveFile(filepath, Library::GetActive()->GetAssetDirectory() / destination);
		if (!wasMoved)
		{
			AL_CORE_ERROR("Couldn't move {0} to {1}", m_AssetInfo.FilePath, destination);
			return false;
		}

		AssetManager::OnAssetRenamed(m_AssetInfo.Handle, destination / filepath.filename());
		return true;
	}

	void ContentBrowserAsset::Activate(CBItemActionResult& actionResult)
	{
		if (m_AssetInfo.Type == AssetType::Scene)
		{
			// TODO: Open in Viewport
		}
		else
		{
			AssetEditorPanel::OpenEditor(AssetManager::GetAsset<Asset>(m_AssetInfo.Handle));
		}
	}

	void ContentBrowserAsset::OnRenamed(const std::string& newName)
	{
		auto filepath = AssetManager::GetFileSystemPath(m_AssetInfo);
		const std::string extension = filepath.extension().string();
		const std::filesystem::path newFilepath = fmt::format("{0}\\{1}{2}", filepath.parent_path().string(), newName, extension);

		const std::string targetName = fmt::format("{0}{1}", newName, extension);
		if (Utils::ToLower(targetName) == Utils::ToLower(filepath.filename().string()))
		{
			FileSystem::RenameFilename(filepath, "temp-rename");
			filepath = fmt::format("{0}\\temp-rename{1}", filepath.parent_path().string(), extension);
		}

		if (FileSystem::RenameFilename(filepath, newName))
		{
			// Update AssetManager with new name
			auto& metadata = AssetManager::GetMetadata(m_AssetInfo.Handle);
			AssetManager::OnAssetRenamed(m_AssetInfo.Handle, newFilepath);
		}
		else
		{
			AL_CORE_ERROR("Couldn't rename {0} to {1}!", filepath.filename().string(), newName);
		}
	}
}
