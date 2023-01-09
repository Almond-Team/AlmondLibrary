#include "TreeContentBrowserPanel.h"

#include <imgui/imgui.h>

#include "Almond/ImGui/ImGuiWidgets.h"
#include "Almond/Utils/CastUtils.h"

using namespace Almond;

TreeContentBrowserPanel::TreeContentBrowserPanel()
{
	m_DirectoryIcon = Texture2D::Create("Resources/Icons/ContentBrowser/DirectoryIcon.png");
	m_FileIcon = Texture2D::Create("Resources/Icons/ContentBrowser/FileIcon.png");
}

void TreeContentBrowserPanel::GetFoldersTree(const std::filesystem::path& path)
{
	if (!path.has_extension())
	{
		if (ImGui::ImageTreeNode(path.stem().string().c_str(), Utils::ToVoidPointerCast(m_DirectoryIcon->GetRendererID())))
		{
			for (auto& directoryEntry : std::filesystem::directory_iterator(path))
			{
				GetFoldersTree(directoryEntry.path());
			}
			ImGui::TreePop();
		}
	}
	else
	{
		// TODO: switch icon by file extension
		const float button_sz = ImGui::GetFontSize() + ImGui::GetStyle().FramePadding.y * 2;
		ImGui::Image(Utils::ToVoidPointerCast(m_FileIcon->GetRendererID()), { button_sz, button_sz }, { 0, 1 }, { 1, 0 });
		ImGui::SameLine();
		if (ImGui::Selectable((path.stem().string() + path.extension().string()).c_str(), m_SelectedFile == path, ImGuiSelectableFlags_AllowDoubleClick))
		{
			if (ImGui::IsMouseDoubleClicked(0))
			{
				m_SelectedFile = path;
			}
		}
	}
}

void TreeContentBrowserPanel::OnImGuiRender(const EditorCamera& camera)
{
	ImGui::Begin("Content Browser");
	GetFoldersTree(m_AssetsPath);
	ImGui::End();
}
