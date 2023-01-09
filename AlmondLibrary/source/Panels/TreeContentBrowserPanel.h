#pragma once
#include "Almond/Renderer/EditorCamera.h"
#include "Almond/Renderer/Texture.h"

namespace Almond
{
	class TreeContentBrowserPanel
	{
	public:
		TreeContentBrowserPanel();

		[[nodiscard]] std::filesystem::path GetAssetsPath() { return m_AssetsPath; }
		[[nodiscard]] std::filesystem::path GetSelectedFileAbsolutePath() const { return  std::filesystem::absolute(m_AssetsPath / m_SelectedFile); }
		[[nodiscard]] std::filesystem::path GetSelectedFilePath() const { return  m_SelectedFile; }

		static void SetAssetsPath(const std::filesystem::path& path) { m_AssetsPath = path; }

		void OnImGuiRender(const EditorCamera& camera);

	private:
		void GetFoldersTree(const std::filesystem::path& path);

	private:
		inline static std::filesystem::path m_AssetsPath = "assets";
		std::filesystem::path m_SelectedFile{};

		Ref<Texture2D> m_DirectoryIcon;
		Ref<Texture2D> m_FileIcon;
	};
}
