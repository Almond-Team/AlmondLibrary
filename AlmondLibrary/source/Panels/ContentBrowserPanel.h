#pragma once

#include "Almond/Renderer/Texture.h"

#include <filesystem>

namespace Almond {

	class ContentBrowserPanel
	{
	public:
		ContentBrowserPanel();

		[[nodiscard]] static std::filesystem::path GetAssetsPath() { return m_AssetsPath; }
		// TODO: Tests for the future 
		// static void SetAssetsPath(const std::filesystem::path& path) { m_AssetsPath = path; }

		void OnImGuiRender();

	private:
		inline static std::filesystem::path m_AssetsPath = "assets";
		std::filesystem::path m_CurrentDirectory;

		Ref<Texture2D> m_DirectoryIcon;
		Ref<Texture2D> m_FileIcon;
	};

}

