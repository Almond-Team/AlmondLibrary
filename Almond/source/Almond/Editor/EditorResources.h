#pragma once

#include "Almond/Renderer/Texture.h"
#include "Almond/Utils/FileSystem.h"

namespace Almond {

	class EditorResources
	{
	public:
		// Generic
		inline static Ref<Texture2D> GearIcon = nullptr;
		inline static Ref<Texture2D> PlusIcon = nullptr;
		inline static Ref<Texture2D> PencilIcon = nullptr;
		inline static Ref<Texture2D> ForwardIcon = nullptr;
		inline static Ref<Texture2D> BackIcon = nullptr;
		inline static Ref<Texture2D> PointerIcon = nullptr;
		inline static Ref<Texture2D> SearchIcon = nullptr;
		inline static Ref<Texture2D> ClearIcon = nullptr;
		inline static Ref<Texture2D> SaveIcon = nullptr;
		inline static Ref<Texture2D> InfoIcon = nullptr;
		inline static Ref<Texture2D> WarningIcon = nullptr;
		inline static Ref<Texture2D> ErrorIcon = nullptr;

		// Icons
		inline static Ref<Texture2D> PointLightIcon = nullptr;
		inline static Ref<Texture2D> CameraIcon = nullptr;
		inline static Ref<Texture2D> AssetIcon = nullptr;

		// Viewport
		inline static Ref<Texture2D> PlayIcon = nullptr;
		inline static Ref<Texture2D> PauseIcon = nullptr;
		inline static Ref<Texture2D> StopIcon = nullptr;
		inline static Ref<Texture2D> SimulateIcon = nullptr;
		inline static Ref<Texture2D> MoveIcon = nullptr;
		inline static Ref<Texture2D> RotateIcon = nullptr;
		inline static Ref<Texture2D> ScaleIcon = nullptr;

		// Window
		inline static Ref<Texture2D> MinimizeIcon = nullptr;
		inline static Ref<Texture2D> MaximizeIcon = nullptr;
		inline static Ref<Texture2D> RestoreIcon = nullptr;
		inline static Ref<Texture2D> CloseIcon = nullptr;

		// Content Browser
		inline static Ref<Texture2D> FolderIcon = nullptr;
		inline static Ref<Texture2D> FileIcon = nullptr;
		inline static Ref<Texture2D> FBXFileIcon = nullptr;
		inline static Ref<Texture2D> OBJFileIcon = nullptr;
		inline static Ref<Texture2D> WAVFileIcon = nullptr;
		//inline static Ref<Texture2D> CSFileIcon = nullptr;
		inline static Ref<Texture2D> PNGFileIcon = nullptr;
		inline static Ref<Texture2D> MaterialFileIcon = nullptr;
		inline static Ref<Texture2D> SceneFileIcon = nullptr;
		inline static Ref<Texture2D> PrefabFileIcon = nullptr;
		inline static Ref<Texture2D> FontFileIcon = nullptr;

		// Node Graph Editor
		inline static Ref<Texture2D> CompileIcon = nullptr;
		inline static Ref<Texture2D> PinValueConnectIcon = nullptr;
		inline static Ref<Texture2D> PinValueDisconnectIcon = nullptr;
		inline static Ref<Texture2D> PinFlowConnectIcon = nullptr;
		inline static Ref<Texture2D> PinFlowDisconnectIcon = nullptr;
		inline static Ref<Texture2D> PinAudioConnectIcon = nullptr;
		inline static Ref<Texture2D> PinAudioDisconnectIcon = nullptr;

		// Textures
<<<<<<< HEAD
		inline static Ref<Texture2D> AlmondLogoTexture = nullptr;
=======
		inline static Ref<Texture2D> HazelLogoTexture = nullptr;
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
		inline static Ref<Texture2D> CheckerboardTexture = nullptr;
		inline static Ref<Texture2D> ShadowTexture = nullptr;
		inline static Ref<Texture2D> TranslucencyTexture = nullptr;

		static void Init()
		{
			// Generic
			GearIcon = LoadTexture("Generic/Gear.png", { "GearIcon", TextureWrap::Clamp });
			PlusIcon = LoadTexture("Generic/Plus.png", { "PlusIcon", TextureWrap::Clamp });
			PencilIcon = LoadTexture("Generic/Pencil.png", { "PencilIcon", TextureWrap::Clamp });
			ForwardIcon = LoadTexture("Generic/Forward.png", { "ForwardIcon", TextureWrap::Clamp });
			BackIcon = LoadTexture("Generic/Back.png", { "BackIcon", TextureWrap::Clamp });
			PointerIcon = LoadTexture("Generic/Pointer.png", { "PointerIcon", TextureWrap::Clamp });
			SearchIcon = LoadTexture("Generic/Search.png", { "SearchIcon", TextureWrap::Clamp });
			ClearIcon = LoadTexture("Generic/Clear.png", { "ClearIcon", TextureWrap::Clamp });
			SaveIcon = LoadTexture("Generic/Save.png", { "ClearIcon", TextureWrap::Clamp });
			InfoIcon = LoadTexture("Generic/Info.png", { "InfoIcon", TextureWrap::Clamp });
			WarningIcon = LoadTexture("Generic/Warning.png", { "WarningIcon", TextureWrap::Clamp });
			ErrorIcon = LoadTexture("Generic/Error.png", { "ErrorIcon", TextureWrap::Clamp });

			// Icons
			PointLightIcon = LoadTexture("Icons/PointLight.png", { "PointLightIcon", TextureWrap::Clamp });
			CameraIcon = LoadTexture("Icons/Camera.png", { "CameraIcon", TextureWrap::Clamp });
			AssetIcon = LoadTexture("Icons/Generic.png", { "GenericIcon", TextureWrap::Clamp });

			// Viewport
			PlayIcon = LoadTexture("Viewport/Play.png", { "PlayIcon", TextureWrap::Clamp });
			PauseIcon = LoadTexture("Viewport/Pause.png", { "PauseIcon", TextureWrap::Clamp });
			StopIcon = LoadTexture("Viewport/Stop.png", { "StopIcon", TextureWrap::Clamp });
			SimulateIcon = LoadTexture("Viewport/Simulate.png", { "SimulateIcon", TextureWrap::Clamp });
			MoveIcon = LoadTexture("Viewport/MoveTool.png", { "MoveIcon", TextureWrap::Clamp });
			RotateIcon = LoadTexture("Viewport/RotateTool.png", { "RotateIcon", TextureWrap::Clamp });
			ScaleIcon = LoadTexture("Viewport/ScaleTool.png", { "ScaleIcon", TextureWrap::Clamp });

			// Window
			MinimizeIcon = LoadTexture("Window/Minimize.png", { "MinimizeIcon", TextureWrap::Clamp });
			MaximizeIcon = LoadTexture("Window/Maximize.png", { "MaximizeIcon", TextureWrap::Clamp });
			RestoreIcon = LoadTexture("Window/Restore.png", { "RestoreIcon", TextureWrap::Clamp });
			CloseIcon = LoadTexture("Window/Close.png", { "CloseIcon", TextureWrap::Clamp });

			// Content Browser
			FolderIcon = LoadTexture("ContentBrowser/Folder.png", { "FolderIcon", TextureWrap::Clamp });
			FileIcon = LoadTexture("ContentBrowser/File.png", { "FileIcon", TextureWrap::Clamp });
			FBXFileIcon = LoadTexture("ContentBrowser/FBX.png", { "FBXFileIcon", TextureWrap::Clamp });
			OBJFileIcon = LoadTexture("ContentBrowser/OBJ.png", { "OBJFileIcon", TextureWrap::Clamp });
			WAVFileIcon = LoadTexture("ContentBrowser/WAV.png", { "WAVFileIcon", TextureWrap::Clamp });
			//CSFileIcon = LoadTexture("ContentBrowser/csc.png", { "CSFileIcon", TextureWrap::Clamp });
			PNGFileIcon = LoadTexture("ContentBrowser/PNG.png", { "PNGFileIcon", TextureWrap::Clamp });
			MaterialFileIcon = LoadTexture("ContentBrowser/Material.png", { "MaterialFileIcon", TextureWrap::Clamp });
<<<<<<< HEAD
			SceneFileIcon = LoadTexture("almond.png", { "SceneFileIcon", TextureWrap::Clamp });
=======
			SceneFileIcon = LoadTexture("hazel.png", { "SceneFileIcon", TextureWrap::Clamp });
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			PrefabFileIcon = LoadTexture("ContentBrowser/Prefab.png", { "PrefabFileIcon", TextureWrap::Clamp });
			FontFileIcon = LoadTexture("ContentBrowser/Font.png", { "FontFileIcon", TextureWrap::Clamp });

			// Node Graph
			CompileIcon = LoadTexture("NodeGraph/Compile.png");
			PinValueConnectIcon = LoadTexture("NodeGraph/Pins/ValueConnect.png");
			PinValueDisconnectIcon = LoadTexture("NodeGraph/Pins/ValueDisconnect.png");
			PinFlowConnectIcon = LoadTexture("NodeGraph/Pins/FlowConnect.png");
			PinFlowDisconnectIcon = LoadTexture("NodeGraph/Pins/FlowDisconnect.png");
			PinAudioConnectIcon = LoadTexture("NodeGraph/Pins/AudioConnect.png");
			PinAudioDisconnectIcon = LoadTexture("NodeGraph/Pins/AudioDisconnect.png");

			// Textures
<<<<<<< HEAD
			AlmondLogoTexture = LoadTexture("A_logo.png");
=======
			HazelLogoTexture = LoadTexture("H_logo.png");
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			CheckerboardTexture = LoadTexture("Checkerboard.tga");
			ShadowTexture = LoadTexture("Panels/Shadow.png", { "ShadowTexture", TextureWrap::Clamp });
			TranslucencyTexture = LoadTexture("Panels/Translucency.png", { "TranslucencyTexture", TextureWrap::Clamp });
		}

		static void Shutdown()
		{
			// Generic
			GearIcon.Reset();
			PlusIcon.Reset();
			PencilIcon.Reset();
			ForwardIcon.Reset();
			BackIcon.Reset();
			PointerIcon.Reset();
			SearchIcon.Reset();
			ClearIcon.Reset();
			SaveIcon.Reset();
			InfoIcon.Reset();
			WarningIcon.Reset();
			ErrorIcon.Reset();

			// Icons
			PointLightIcon.Reset();
			CameraIcon.Reset();
			AssetIcon.Reset();

			// Viewport
			PlayIcon.Reset();
			PauseIcon.Reset();
			StopIcon.Reset();
			SimulateIcon.Reset();
			MoveIcon.Reset();
			RotateIcon.Reset();
			ScaleIcon.Reset();

			// Window
			MinimizeIcon.Reset();
			MaximizeIcon.Reset();
			RestoreIcon.Reset();
			CloseIcon.Reset();

			// Content Browser
			FolderIcon.Reset();
			FileIcon.Reset();
			FBXFileIcon.Reset();
			OBJFileIcon.Reset();
			WAVFileIcon.Reset();
			//CSFileIcon.Reset();
			PNGFileIcon.Reset();
			MaterialFileIcon.Reset();
			SceneFileIcon.Reset();
			PrefabFileIcon.Reset();
			FontFileIcon.Reset();

			// Node Graph
			CompileIcon.Reset();
			PinValueConnectIcon.Reset();
			PinValueDisconnectIcon.Reset();
			PinFlowConnectIcon.Reset();
			PinFlowDisconnectIcon.Reset();
			PinAudioConnectIcon.Reset();
			PinAudioDisconnectIcon.Reset();

			// Textures
<<<<<<< HEAD
			AlmondLogoTexture.Reset();
=======
			HazelLogoTexture.Reset();
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			CheckerboardTexture.Reset();
			ShadowTexture.Reset();
			TranslucencyTexture.Reset();
		}

	private:
		static Ref<Texture2D> LoadTexture(const std::filesystem::path& relativePath, const TextureProperties& properties = TextureProperties())
		{
			const std::filesystem::path path = std::filesystem::path("Resources") / "Editor" / relativePath;

			if (!FileSystem::Exists(path))
			{
				AL_CORE_FATAL("Failed to load icon {0}! The file doesn't exist.", path.string());
				AL_CORE_VERIFY(false);
				return nullptr;
			}

			return Texture2D::Create(path.string(), properties);
		}
	};

}
