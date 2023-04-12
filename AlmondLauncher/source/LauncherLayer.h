#pragma once

#include <Almond/Core/Layers/Layer.h>
#include <Almond/Core/Ref.h>
#include <Almond/library/UserPreferences.h>
#include <Almond/Renderer/Texture.h>

#include <imgui/imgui.h>

#include <filesystem>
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
