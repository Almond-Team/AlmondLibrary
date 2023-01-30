#pragma once

#include "Almond.h"
#include "imgui.h"

#include "Almond/Library/UserPreferences.h"

#include <functional>

namespace Almond
{
	struct LauncherProperties
	{
		Ref<UserPreferences> UserPreferences;
		std::string InstallPath;
		std::function<void(std::string)> LibraryOpenedCallback;
	};

	class LauncherLayer : public Layer
	{
	public:
		LauncherLayer(LauncherProperties properties);
		virtual ~LauncherLayer() override;

		virtual void OnAttach() override;
		virtual void OnDetach() override;

		virtual void OnImGuiRender() override;

	private:
		void CreateLibrary(const std::filesystem::path& libraryPath);
		void AddLibraryToRecents(const std::filesystem::path& libraryPath);

	private:
		LauncherProperties m_Properties;
		ImGuiID m_HoveredLibraryID;
		Ref<Texture2D> m_AlmondLogoTexture;
	};

}
