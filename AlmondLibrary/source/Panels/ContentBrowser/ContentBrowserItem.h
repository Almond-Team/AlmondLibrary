#pragma once

#include "Almond/Renderer/Texture.h"
#include "Almond/Asset/AssetMetadata.h"

#include <filesystem>
#include <map>

namespace Almond
{
#define MAX_INPUT_BUFFER_LENGTH 128


	enum class ContentBrowserAction
	{
		None                = 0,
		Refresh             = BIT(0),
		ClearSelections     = BIT(1),
		Selected            = BIT(2),
		Hovered             = BIT(3),
		Renamed             = BIT(4),
		NavigateToThis      = BIT(5),
		OpenDeleteDialogue  = BIT(6),
		SelectToHere        = BIT(7),
		Moved               = BIT(8),
		ShowInExplorer      = BIT(9),
		OpenExternal        = BIT(10),
		Reload              = BIT(11),
		Copy				= BIT(12),
		Duplicate			= BIT(13),
		StartRenaming		= BIT(14)
	};

	struct CBItemActionResult
	{
		uint16_t Field = 0;

		void Set(ContentBrowserAction flag, bool value)
		{
			if (value)
			{
				Field |= static_cast<uint16_t>(flag);
			}
			else
			{
				Field &= ~static_cast<uint16_t>(flag);
			}
		}

		[[nodiscard]] bool IsSet(ContentBrowserAction flag) const { return static_cast<uint16_t>(flag) & Field; }
	};

	class ContentBrowserItem : public RefCounted
	{
	public:
		enum class ItemType : uint16_t
		{
			Directory, Asset
		};
	public:
<<<<<<< HEAD
		ContentBrowserItem(ItemType type, AssetHandle id, std::string name, const Ref<Texture2D>& icon);
=======
		ContentBrowserItem(ItemType type, AssetHandle id, const std::string& name, const Ref<Texture2D>& icon);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
		virtual ~ContentBrowserItem() = default;

		void OnRenderBegin();
		CBItemActionResult OnRender();
		void OnRenderEnd();

		virtual void Delete() {}
		virtual bool Move(const std::filesystem::path& destination) { return false; }

		AssetHandle GetID() const { return m_ID; }
		ItemType GetType() const { return m_Type; }
		const std::string& GetName() const { return m_Name; }

		const Ref<Texture2D>& GetIcon() const { return m_Icon; }

		virtual void Activate(CBItemActionResult& actionResult) {}
		void StartRenaming();
		void StopRenaming();
		bool IsRenaming() const { return m_IsRenaming; }

		void Rename(const std::string& newName);

	private:
		virtual void OnRenamed(const std::string& newName) { m_Name = newName; }
		virtual void RenderCustomContextItems() {}
		virtual void UpdateDrop(CBItemActionResult& actionResult) {}

		void OnContextMenuOpen(CBItemActionResult& actionResult);

	protected:
		ItemType m_Type;
		AssetHandle m_ID;
		std::string m_Name;
		Ref<Texture2D> m_Icon;

		bool m_IsRenaming = false;
		bool m_IsDragging = false;

	private:
		friend class ContentBrowserPanel;
	};

	struct DirectoryInfo : RefCounted
	{
		AssetHandle Handle;
		Ref<DirectoryInfo> Parent;

		std::filesystem::path FilePath;

		std::vector<AssetHandle> Assets;

		std::map<AssetHandle, Ref<DirectoryInfo>> SubDirectories;
	};

	class ContentBrowserDirectory : public ContentBrowserItem
	{
	public:
		ContentBrowserDirectory(const Ref<DirectoryInfo>& directoryInfo);
		virtual ~ContentBrowserDirectory();

		Ref<DirectoryInfo>& GetDirectoryInfo() { return m_DirectoryInfo; }

		virtual void Delete() override;
		virtual bool Move(const std::filesystem::path& destination) override;

	private:
		virtual void Activate(CBItemActionResult& actionResult) override;
		virtual void OnRenamed(const std::string& newName) override;
		virtual void UpdateDrop(CBItemActionResult& actionResult) override;

		void UpdateDirectoryPath(Ref<DirectoryInfo> directoryInfo, const std::filesystem::path& newParentPath, const std::filesystem::path& newName);

	private:
		Ref<DirectoryInfo> m_DirectoryInfo;
	};

	class ContentBrowserAsset : public ContentBrowserItem
	{
	public:
		ContentBrowserAsset(const AssetMetadata& assetInfo, const Ref<Texture2D>& icon);
		virtual ~ContentBrowserAsset();

		const AssetMetadata& GetAssetInfo() const { return m_AssetInfo; }

		virtual void Delete() override;
		virtual bool Move(const std::filesystem::path& destination) override;

	private:
		virtual void Activate(CBItemActionResult& actionResult) override;
		virtual void OnRenamed(const std::string& newName) override;

	private:
		AssetMetadata m_AssetInfo;
	};

	namespace Utils
	{
		static std::string ContentBrowserItemTypeToString(ContentBrowserItem::ItemType type)
		{
			switch (type)
			{
<<<<<<< HEAD
				case ContentBrowserItem::ItemType::Asset: return "Asset";
				case ContentBrowserItem::ItemType::Directory: return "Directory";
=======
			case ContentBrowserItem::ItemType::Asset: return "Asset";
			case ContentBrowserItem::ItemType::Directory: return "Directory";
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			}

			return "Unknown";
		}
	}
}
