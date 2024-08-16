#include "alpch.h"
#include "ThumbnailCache.h"

#include "Almond/Library/Library.h"

#include "Almond/Serialization/FileStream.h"

#include "Almond/Renderer/Renderer.h"

namespace Almond {

	namespace Utils {

		static std::filesystem::path GetCacheDirectory()
		{
			return "Resources/Cache/Thumbnails";
		}

		static void CreateCacheDirectoryIfNeeded()
		{
			std::filesystem::path cacheDirectory = GetCacheDirectory();
			if (!std::filesystem::exists(cacheDirectory))
				std::filesystem::create_directories(cacheDirectory);
		}

		static std::filesystem::path GetThumbnailFilepath(AssetHandle assetHandle)
		{
			return Utils::GetCacheDirectory() / std::format("{}.thumbnail", assetHandle);
		}
	}

	ThumbnailCache::ThumbnailCache()
	{
	}

	ThumbnailCache::~ThumbnailCache()
	{
	}


	bool ThumbnailCache::HasThumbnail(const AssetHandle& assetHandle)
	{
		bool isInMemoryCache = m_ThumbnailImages.contains(assetHandle);
		if (isInMemoryCache)
			return true;

		std::filesystem::path filepath = Utils::GetThumbnailFilepath(assetHandle);
		return FileSystem::Exists(filepath);
	}

	uint64_t ThumbnailCache::GetThumbnailTimestamp(const AssetHandle& assetHandle)
	{
		if (!HasThumbnail(assetHandle))
			return 0;

		if (m_ThumbnailImages.contains(assetHandle))
			return m_ThumbnailImages.at(assetHandle).LastWriteTime;
		else
			return ReadTimestampFromDisk(assetHandle);
	}

	uint64_t ThumbnailCache::GetAssetTimestamp(const AssetHandle& assetHandle)
	{
		// TODO(Yan): possibly move this to asset system - it should be aware of unloaded assets on disk too
		uint64_t lastWriteTime = FileSystem::GetLastWriteTime(Library::GetEditorAssetManager()->GetFileSystemPath(assetHandle));

		// if asset is a mesh or static mesh, then get the lastwrite time of the meshsource file
		AssetHandle meshSourceHandle = 0;
		if (Library::GetEditorAssetManager()->GetAssetType(assetHandle) == AssetType::Mesh)
		{
			auto mesh = Library::GetEditorAssetManager()->GetAsset(assetHandle).As<Mesh>();
			meshSourceHandle = mesh->GetMeshSource();
		}
		else if (Library::GetEditorAssetManager()->GetAssetType(assetHandle) == AssetType::StaticMesh)
		{
			auto staticMesh = Library::GetEditorAssetManager()->GetAsset(assetHandle).As<StaticMesh>();
			meshSourceHandle = staticMesh->GetMeshSource();
		}
		if (meshSourceHandle)
		{
			lastWriteTime = std::max(lastWriteTime, FileSystem::GetLastWriteTime(Library::GetEditorAssetManager()->GetFileSystemPath(meshSourceHandle)));
		}

		return lastWriteTime;
	}

	bool ThumbnailCache::IsThumbnailCurrent(const AssetHandle& assetHandle)
	{
		return GetThumbnailTimestamp(assetHandle) >= GetAssetTimestamp(assetHandle);
	}

	Ref<Image2D> ThumbnailCache::GetThumbnailImage(const AssetHandle& assetHandle)
	{
		if (!HasThumbnail(assetHandle))
			return nullptr;

		if (!m_ThumbnailImages.contains(assetHandle))
			LoadFromDiskToMemoryCache(assetHandle);
			
		return m_ThumbnailImages.at(assetHandle).Image;
	}

	void ThumbnailCache::SetThumbnailImage(const AssetHandle& assetHandle, const Ref<Image2D>& image, uint64_t timestamp)
	{
		m_ThumbnailImages[assetHandle] = { image, timestamp };
		WriteThumbnailFile(assetHandle, image, timestamp);
	}

	void ThumbnailCache::Clear()
	{
		m_ThumbnailImages.clear();
	}

	bool ThumbnailCache::LoadFromDiskToMemoryCache(const AssetHandle& assetHandle)
	{
		std::filesystem::path filepath = Utils::GetThumbnailFilepath(assetHandle);
		if (!FileSystem::Exists(filepath))
			return false;

		FileStreamReader stream(filepath);

		ThumbnailFileHeader header;
		stream.ReadRaw(header);

		Buffer imageDataBuffer;
		stream.ReadBuffer(imageDataBuffer);

		// NOTE(Yan): What if thumbnail size preference differs from cached image?
		ImageSpecification spec;
		spec.DebugName = "ThumbnailCache-Image";
		spec.Width = header.Width;
		spec.Height = header.Height;
		spec.Transfer = true;
		Ref<Image2D> image = Image2D::Create(spec);
		image->Invalidate();
		image->SetData(imageDataBuffer);
		imageDataBuffer.Release();
		m_ThumbnailImages[assetHandle] = { image, header.LastWriteTime };
		return true;
	}

	uint64_t ThumbnailCache::ReadTimestampFromDisk(const AssetHandle& assetHandle)
	{
		std::filesystem::path filepath = Utils::GetThumbnailFilepath(assetHandle);
		if (!FileSystem::Exists(filepath))
			return 0;
		
		FileStreamReader stream(filepath);
		ThumbnailFileHeader header;
		stream.ReadRaw(header);
		return header.LastWriteTime;
	}

	void ThumbnailCache::WriteThumbnailFile(const AssetHandle& assetHandle, const Ref<Image2D> image&, uint64_t lastWriteTime)
	{
		Renderer::Submit([assetHandle, image, lastWriteTime]()
		{
			Utils::CreateCacheDirectoryIfNeeded();
			std::filesystem::path filepath = Utils::GetThumbnailFilepath(assetHandle);

			// Get image data from GPU
			Buffer imageDataBuffer;
			image->CopyToHostBuffer(imageDataBuffer);

			ThumbnailFileHeader header;
			header.LastWriteTime = lastWriteTime;
			header.Width = static_cast<uint16_t>(image->GetWidth());
			header.Height = static_cast<uint16_t>(image->GetHeight());

			FileStreamWriter stream(filepath);
			stream.WriteRaw(header);
			stream.WriteBuffer(imageDataBuffer);

			imageDataBuffer.Release();
		});
	}

}