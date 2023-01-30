#pragma once

#include "Almond/Renderer/Texture.h"

#include "Vulkan.h"

#include "VulkanImage.h"

namespace Almond {

	class VulkanTexture2D : public Texture2D
	{
	public:
		VulkanTexture2D(const std::string& path, const TextureProperties& properties);
		VulkanTexture2D(ImageFormat format, uint32_t width, uint32_t height, const void* data, const TextureProperties& properties);
		~VulkanTexture2D() override;
		virtual void Resize(const glm::uvec2& size) override;
		virtual void Resize(uint32_t width, uint32_t height) override;

		void Invalidate();

		[[nodiscard]] virtual ImageFormat GetFormat() const override { return m_Format; }
		virtual uint32_t GetWidth() const override { return m_Width; }
		virtual uint32_t GetHeight() const override { return m_Height; }
		[[nodiscard]] virtual glm::uvec2 GetSize() const override { return {m_Width, m_Height }; }

		virtual void Bind(uint32_t slot = 0) const override;

		[[nodiscard]] virtual Ref<Image2D> GetImage() const override { return m_Image; }
		[[nodiscard]] const VkDescriptorImageInfo& GetVulkanDescriptorInfo() const { return m_Image.As<VulkanImage2D>()->GetDescriptorInfo(); }

		void Lock() override;
		void Unlock() override;

		Buffer GetWriteableBuffer() override;
		[[nodiscard]] bool Loaded() const override { return m_ImageData; }
		[[nodiscard]] const std::string& GetPath() const override;
		[[nodiscard]] uint32_t GetMipLevelCount() const override;
		[[nodiscard]] virtual std::pair<uint32_t, uint32_t> GetMipSize(uint32_t mip) const override;

		void GenerateMips();

		[[nodiscard]] virtual uint64_t GetHash() const override { return reinterpret_cast<uint64_t>(m_Image.As<VulkanImage2D>()->GetDescriptorInfo().imageView); }
	private:
		bool LoadImage(const std::string& path);
	private:
		std::string m_Path;
		uint32_t m_Width;
		uint32_t m_Height;
		TextureProperties m_Properties;

		Buffer m_ImageData;

		Ref<Image2D> m_Image;

		ImageFormat m_Format = ImageFormat::None;
	};

	class VulkanTextureCube : public TextureCube
	{
	public:
		VulkanTextureCube(ImageFormat format, uint32_t width, uint32_t height, const void* data, const TextureProperties& properties);
		VulkanTextureCube(const std::string& path, const TextureProperties& properties);
		void Release();
		~VulkanTextureCube() override;

#if EMPTY
		virtual const std::string& GetPath() const override { return std::string(); }
#endif
		virtual void Bind(uint32_t slot = 0) const override {}

		[[nodiscard]] virtual ImageFormat GetFormat() const override { return m_Format; }

		[[nodiscard]] virtual uint32_t GetWidth() const override{ return m_Width; }
		[[nodiscard]] virtual uint32_t GetHeight() const override { return m_Height; }
		[[nodiscard]] virtual glm::uvec2 GetSize() const override { return {m_Width, m_Height}; }

		[[nodiscard]] virtual uint32_t GetMipLevelCount() const override;
		[[nodiscard]] virtual std::pair<uint32_t, uint32_t> GetMipSize(uint32_t mip) const override;

		[[nodiscard]] virtual uint64_t GetHash() const override { return reinterpret_cast<uint64_t>(m_Image); }

		[[nodiscard]] const VkDescriptorImageInfo& GetVulkanDescriptorInfo() const { return m_DescriptorImageInfo; }
		VkImageView CreateImageViewSingleMip(uint32_t mip);

		void GenerateMips(bool readonly = false);
	private:
		void Invalidate();
	private:
		ImageFormat m_Format = ImageFormat::None;
		uint32_t m_Width = 0, m_Height = 0;
		TextureProperties m_Properties;

		bool m_MipsGenerated = false;

		Buffer m_LocalStorage;
		VmaAllocation m_MemoryAlloc;
		VkImage m_Image { nullptr };
		VkDescriptorImageInfo m_DescriptorImageInfo = {};
	};

}
