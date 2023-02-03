#pragma once

#include "AssetEditorPanel.h"
<<<<<<< HEAD
=======
#include "Almond/Renderer/Mesh.h"
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

namespace Audio
{
	struct SoundConfig;
}

namespace Almond
{
<<<<<<< HEAD
=======

>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	struct SoundConfig;

	class PhysicsMaterialEditor : public AssetEditor
	{
	public:
		PhysicsMaterialEditor();

		virtual void SetAsset(const Ref<Asset>& asset) override { m_Asset = static_cast<Ref<PhysicsMaterial>>(asset); }

	private:
		virtual void OnClose() override;
		virtual void Render() override;

	private:
		Ref<PhysicsMaterial> m_Asset;
	};

	class MaterialEditor : public AssetEditor
	{
	public:
		MaterialEditor();

		virtual void SetAsset(const Ref<Asset>& asset) override { m_MaterialAsset = static_cast<Ref<MaterialAsset>>(asset); }

	private:
		virtual void OnClose() override;
		virtual void Render() override;

	private:
		Ref<MaterialAsset> m_MaterialAsset;
	};

	class TextureViewer : public AssetEditor
	{
	public:
		TextureViewer();

		virtual void SetAsset(const Ref<Asset>& asset) override { m_Asset = static_cast<Ref<Texture>>(asset); }

	private:
		virtual void OnClose() override;
		virtual void Render() override;

	private:
		Ref<Texture> m_Asset;
	};

	class AudioFileViewer : public AssetEditor
	{
	public:
		AudioFileViewer();

		virtual void SetAsset(const Ref<Asset>& asset) override;

	private:
		virtual void OnClose() override;
		virtual void Render() override;

	private:
		Ref<AudioFile> m_Asset;
	};

	class SoundConfigEditor : public AssetEditor
	{
	public:
		SoundConfigEditor();

		virtual void SetAsset(const Ref<Asset>& asset) override;

	private:
		virtual void OnClose() override;
		virtual void Render() override;

	private:
		Ref<SoundConfig> m_Asset;
	};

}

