#pragma once

#include <functional>
#include <algorithm>
#include <fstream>
#include <string>
#include <regex>
#include <utility>
#include <set>
#include <vector>
#include <array>
#include <cstdio>
#include <cassert>

namespace Almond
{

#define II_HEADER_CACHE_SIZE (1024)
#define IMAGEINFO_IMAGEINFO_H

	enum class IIFormat : uint8_t
	{
		II_FORMAT_UNKNOWN = 0,
		II_FORMAT_BMP,
		II_FORMAT_DDS,
		II_FORMAT_GIF,
		II_FORMAT_HDR,
		II_FORMAT_ICO,
		II_FORMAT_JPEG,
		II_FORMAT_PNG,
		II_FORMAT_PSD,
		II_FORMAT_TGA,
		II_FORMAT_TIFF,
		II_FORMAT_WEBP,
	};

	enum class IIErrorCode : uint8_t
	{
		II_ERR_OK = 0,
		II_ERR_UNRECOGNIZED_FORMAT,
	};

	class IIFileReader
	{
	public:
		explicit IIFileReader(FILE* file) : m_File(file) {}

		[[nodiscard]] size_t Size() const
		{
			if (m_File != nullptr) {
				fseek(m_File, 0, SEEK_END);
				return ftell(m_File);
			}

			return 0;
		}

		void Read(void* buf, off_t offset, size_t size) const
		{
			fseek(m_File, offset, SEEK_SET);
			fread(buf, 1, size, m_File);
		}

	private:
		FILE* m_File = nullptr;
	};

	class IIFilePathReader
	{
	public:
		explicit IIFilePathReader(const std::string& path) : m_File(path, std::ios::in | std::ios::binary) {}

		~IIFilePathReader()
		{
			if (m_File.is_open())
			{
				m_File.close();
			}
		}

		size_t Size()
		{
			if (m_File.is_open())
			{
				m_File.seekg(0, std::ios::end);
				return m_File.tellg();
			}

			return 0;
		}

		void Read(void* buf, off_t offset, size_t size)
		{
			m_File.seekg(offset, std::ios::beg);
			m_File.read(static_cast<char*>(buf), static_cast<std::streamsize>(size));
		}

	private:
		std::ifstream m_File;
	};

	class IIFileStreamReader
	{
	public:
		explicit IIFileStreamReader(std::ifstream& file) : m_File(file) {}

		explicit IIFileStreamReader(std::ifstream* file) : m_File(*file) {}

		[[nodiscard]] size_t Size() const
		{
			if (m_File.is_open()) {
				m_File.seekg(0, std::ios::end);
				return m_File.tellg();
			}

			return 0;
		}

		void Read(void* buf, off_t offset, size_t size) const
		{
			m_File.seekg(offset, std::ios::beg);
			m_File.read(static_cast<char*>(buf), static_cast<std::streamsize>(size));
		}

	private:
		std::ifstream& m_File;
	};

	struct IIRawData
	{
		IIRawData(const void* d, size_t s) : Data(d), Length(s) {}

		const void* Data = nullptr;
		size_t Length = 0;
	};

	class IIRawDataReader
	{
	public:
		explicit IIRawDataReader(IIRawData data) : m_Data(data) {}

		[[nodiscard]] size_t Size() const
		{
			return m_Data.Length;
		}

		void Read(void* buf, off_t offset, size_t size) const
		{
			memcpy(buf, static_cast<const char*>(m_Data.Data) + offset, size);
		}

	private:
		IIRawData m_Data;
	};

	class IIBuffer
	{
	public:
		IIBuffer() = default;

		explicit IIBuffer(size_t size)
		{
			Alloc(size);
		}

		void Alloc(size_t size)
		{
			m_Size = size;
			m_Data = std::shared_ptr<uint8_t>(new uint8_t[size], std::default_delete<uint8_t[]>());
		}

		[[nodiscard]] const uint8_t* Data() const
		{
			return m_Data.get();
		}

		uint8_t* Data()
		{
			return m_Data.get();
		}

		[[nodiscard]] size_t Size() const
		{
			return m_Size;
		}

		uint8_t& operator[](int offset)
		{
			return m_Data.get()[offset];
		}

		uint8_t operator[](int offset) const
		{
			return m_Data.get()[offset];
		}

	public:
		uint8_t ReadU8(off_t offset)
		{
			return ReadInt<uint8_t>(offset, false);
		}

		int8_t ReadS8(off_t offset)
		{
			return ReadInt<int8_t>(offset, false);
		}

		uint16_t ReadU16LE(off_t offset)
		{
			return ReadInt<uint16_t>(offset, false);
		}

		uint16_t ReadU16BE(off_t offset)
		{
			return ReadInt<uint16_t>(offset, true);
		}

		int16_t ReadS16LE(off_t offset)
		{
			return ReadInt<int16_t>(offset, false);
		}

		int16_t ReadS16BE(off_t offset)
		{
			return ReadInt<int16_t>(offset, true);
		}

		uint32_t ReadU32LE(off_t offset)
		{
			return ReadInt<uint32_t>(offset, false);
		}

		uint32_t ReadU32BE(off_t offset)
		{
			return ReadInt<uint32_t>(offset, true);
		}

		int32_t ReadS32LE(off_t offset)
		{
			return ReadInt<int32_t>(offset, false);
		}

		int32_t ReadS32BE(off_t offset)
		{
			return ReadInt<int32_t>(offset, true);
		}

		uint64_t ReadU64LE(off_t offset)
		{
			return ReadInt<uint64_t>(offset, false);
		}

		uint64_t ReadU64BE(off_t offset)
		{
			return ReadInt<uint64_t>(offset, true);
		}

		int64_t ReadS64LE(off_t offset)
		{
			return ReadInt<int64_t>(offset, false);
		}

		int64_t ReadS64BE(off_t offset)
		{
			return ReadInt<int64_t>(offset, true);
		}

		template<typename T>
		T ReadInt(off_t offset, bool swapEndian = false)
		{
			T val = *((T*)(Data() + offset));
			return swapEndian ? SwapE<T>(val) : val;
		}

		std::string ReadString(off_t offset, size_t size)
		{
			return { reinterpret_cast<char*>(Data()) + offset, size };
		}

		std::string ToString()
		{
			return { reinterpret_cast<char*>(Data()), Size() };
		}

		bool Cmp(off_t offset, size_t size, const void* buf)
		{
			return memcmp(Data() + offset, buf, size) == 0;
		}

		bool CmpAnyOf(off_t offset, size_t size, const std::initializer_list<const void*>& bufList)
		{
			return std::ranges::any_of(bufList, [this, offset, size](const void* buf) {
				return memcmp(Data() + offset, buf, size) == 0;
				});
		}

	private:
		template<typename T>
		static T SwapE(T u) {
			union
			{
				T u;
				uint8_t u8[sizeof(T)];
			} source{}, dest{};
			source.u = u;
			for (size_t k = 0; k < sizeof(T); k++)
			{
				dest.u8[k] = source.u8[sizeof(T) - k - 1];
			}
			return dest.u;
		}

	private:
		std::shared_ptr<uint8_t> m_Data = nullptr;
		size_t m_Size = 0;
	};

	typedef std::function<void(void* buf, off_t offset, size_t size)> IIReadFunc;

	class IIReadInterface {
	public:
		IIReadInterface() = delete;

		IIReadInterface(IIReadFunc& readFunc, size_t length)
			: m_ReadFunc(readFunc), m_Length(length)
		{
			m_HeaderCache.Alloc(std::min(static_cast<size_t>(II_HEADER_CACHE_SIZE), length));
			Read(m_HeaderCache.Data(), 0, m_HeaderCache.Size());
		}

		IIBuffer ReadBuffer(off_t offset, size_t size)
		{
			AL_CORE_ASSERT(offset >= 0);
			AL_CORE_ASSERT(offset + size <= m_Length);
			IIBuffer buffer(size);
			if (offset + size <= m_HeaderCache.Size())
			{
				memcpy(buffer.Data(), m_HeaderCache.Data() + offset, size);
			}
			else if (offset < static_cast<off_t>(m_HeaderCache.Size()) && m_HeaderCache.Size() - offset >= (II_HEADER_CACHE_SIZE / 4))
			{
				const size_t head = m_HeaderCache.Size() - offset;
				memcpy(buffer.Data(), m_HeaderCache.Data() + offset, head);
				Read(buffer.Data() + head, offset + static_cast<off_t>(head), size - head);
			}
			else
			{
				Read(buffer.Data(), offset, size);
			}

			return buffer;
		}

		[[nodiscard]] size_t Length() const
		{
			return m_Length;
		}

	private:
		void Read(void* buf, off_t offset, size_t size) const
		{
			m_ReadFunc(buf, offset, size);
		}

	private:
		IIReadFunc& m_ReadFunc;
		size_t m_Length = 0;
		IIBuffer m_HeaderCache;
	};

	typedef std::function<bool(size_t length, IIReadInterface& ri,
		int64_t& width, int64_t& height,
		std::vector<std::array<int64_t, 2>>& entrySizes)> IIProcessFunc;

	struct IIDetector {
		IIDetector(IIFormat f, const char* e, const char* fe, const char* mt, IIProcessFunc p)
			: Format(f), Ext(e), FullExt(fe), Mimetype(mt), Process(std::move(p)) {}

		IIFormat Format;
		const char* Ext;
		const char* FullExt;
		const char* Mimetype;
		IIProcessFunc Process;
	};

	static const std::vector<IIDetector> s_IIDetectors = { // NOLINT(cert-err58-cpp)
		///////////////////////// BMP /////////////////////////
		// https://www.fileformat.info/format/bmp/corion.htm
		IIDetector(IIFormat::II_FORMAT_BMP, "bmp", "bmp", "image/bmp",
			[](size_t length, IIReadInterface& ri, int64_t& width, int64_t& height, std::vector<std::array<int64_t, 2>>& entrySizes) -> bool
			{
				if (length < 26) return false;
				auto buffer = ri.ReadBuffer(0, 26);
				if (!buffer.Cmp(0, 2, "BM")) return false;
				width = buffer.ReadS32LE(18);
				height = std::abs(buffer.ReadS32LE(22)); // bmp height can be negative, it means flip Y
				return true;
			}),

		///////////////////////// DDS /////////////////////////
		IIDetector(IIFormat::II_FORMAT_DDS, "dds", "dds", "image/dds",
			[](size_t length, IIReadInterface& ri, int64_t& width, int64_t& height, std::vector<std::array<int64_t, 2>>& entrySizes) -> bool
			{
				if (length < 20) return false;
				auto buffer = ri.ReadBuffer(0, 20);
				if (!buffer.Cmp(0, 4, "DDS ")) return false;
				height = buffer.ReadU32LE(12);
				width = buffer.ReadU32LE(16);
				return true;
			}),

		///////////////////////// GIF /////////////////////////
		// https://www.fileformat.info/format/gif/corion.htm
		IIDetector(IIFormat::II_FORMAT_GIF, "gif", "gif", "image/gif",
			[](size_t length, IIReadInterface& ri, int64_t& width, int64_t& height, std::vector<std::array<int64_t, 2>>& entrySizes) -> bool
			{
				if (length < 10) return false;
				auto buffer = ri.ReadBuffer(0, 10);
				if (!buffer.CmpAnyOf(0, 6, {"GIF87a", "GIF89a"})) return false;
				width = buffer.ReadU16LE(6);
				height = buffer.ReadU16LE(8);
				return true;
			}),

		///////////////////////// HDR /////////////////////////
		// http://paulbourke.net/dataformats/pic/
		IIDetector(IIFormat::II_FORMAT_HDR, "hdr", "hdr", "image/vnd.radiance",
			[](size_t length, IIReadInterface& ri, int64_t& width, int64_t& height, std::vector<std::array<int64_t, 2>>& entrySizes) -> bool
			{
				if (length < 6) return false;
				auto buffer = ri.ReadBuffer(0, 6);
				if (!buffer.CmpAnyOf(0, 6, {"#?RGBE", "#?XYZE"})) return false;
				int read = 6;
				std::string header;
				static const std::regex XPattern(R"(\s[+-]X\s(\d+)\s)");
				static const std::regex YPattern(R"(\s[+-]Y\s(\d+)\s)");
				while (read < static_cast<int>(length))
				{
					constexpr size_t piece = 64;
					header += ri.ReadBuffer(read, std::min<size_t>(length - read, piece)).ToString();
					read += piece;
					std::smatch xResults;
					std::smatch yResults;
					std::regex_search(header, xResults, XPattern);
					std::regex_search(header, yResults, YPattern);
					if (xResults.size() >= 2 && yResults.size() >= 2) 
					{
						width = std::stol(xResults.str(1));
						height = std::stol(yResults.str(1));
						return true;
					}
				}
				return false;
			}),

		///////////////////////// ICO /////////////////////////
		IIDetector(IIFormat::II_FORMAT_ICO, "ico", "ico", "image/ico",
			[](size_t length, IIReadInterface& ri, int64_t& width, int64_t& height, std::vector<std::array<int64_t, 2>>& entrySizes) -> bool
			{
				if (length < 6) return false;
				auto buffer = ri.ReadBuffer(0, 6);
				if (!buffer.Cmp(0, 4, "\x00\x00\x01\x00")) return false;
				const uint16_t entryCount = buffer.ReadU16LE(4);
				if (entryCount == 0) return false;
				constexpr int ENTRY_SIZE = 16;
				const off_t entryTotalSize = entryCount * ENTRY_SIZE;
				off_t offset = 6;
				if (length < static_cast<size_t>(offset + entryTotalSize)) return false;
				buffer = ri.ReadBuffer(offset, entryTotalSize);
				offset += entryTotalSize;

				std::vector<std::array<int64_t, 2>> sizes;
				for (int i = 0; i < entryCount; ++i) 
				{
					const uint8_t w1 = buffer.ReadU8(i * ENTRY_SIZE);
					const uint8_t h1 = buffer.ReadU8(i * ENTRY_SIZE + 1);
					const int64_t w2 = w1 == 0 ? 256 : w1;
					const int64_t h2 = h1 == 0 ? 256 : h1;
					sizes.push_back({w2, h2});

					const uint32_t bytes = buffer.ReadS32LE(i * ENTRY_SIZE + 8);
					offset += bytes;
				}

				if (length < static_cast<size_t>(offset)) return false;

				width = sizes.front()[0];
				height = sizes.front()[1];

				sizes.swap(entrySizes);

				return true;
			}),


		///////////////////////// JPEG /////////////////////////
		// https://www.fileformat.info/format/jpeg/corion.htm
		IIDetector(IIFormat::II_FORMAT_JPEG, "jpg", "jpeg", "image/jpeg",
			[](size_t length, IIReadInterface& ri, int64_t& width, int64_t& height, std::vector<std::array<int64_t, 2>>& entrySizes) -> bool
			{
				if (length < 2) return false;
				auto buffer = ri.ReadBuffer(0, 2);
				if (!buffer.Cmp(0, 2, "\xFF\xD8")) return false;

				off_t offset = 2;
				while (offset + 9 <= static_cast<off_t>(length)) 
				{
					buffer = ri.ReadBuffer(offset, 9);
					const uint16_t sectionSize = buffer.ReadU16BE(2);

					// 0xFFC0 is baseline standard (SOF0)
					// 0xFFC1 is baseline optimized (SOF1)
					// 0xFFC2 is progressive (SOF2)
					if (buffer.CmpAnyOf(0, 2, {"\xFF\xC0", "\xFF\xC1", "\xFF\xC2"}))
					{
						height = buffer.ReadU16BE(5);
						width = buffer.ReadU16BE(7);
						return true;
					}
					offset += sectionSize + 2;
				}

				return false;
			}),



		///////////////////////// PNG /////////////////////////
		// https://www.fileformat.info/format/png/corion.htm
		IIDetector(IIFormat::II_FORMAT_PNG, "png", "png", "image/png",
			[](size_t length, IIReadInterface& ri, int64_t& width, int64_t& height, std::vector<std::array<int64_t, 2>>& entrySizes) -> bool
			{
				if (length < 4) return false;
				auto buffer = ri.ReadBuffer(0, std::min<size_t>(length, 40));
				if (!buffer.Cmp(0, 4, "\x89PNG")) return false;

				const std::string firstChunkType = buffer.ReadString(12, 4);
				if (firstChunkType == "IHDR" && buffer.Size() >= 24) 
				{
					width = buffer.ReadU32BE(16);
					height = buffer.ReadU32BE(20);
					return true;
				}
				if (firstChunkType == "CgBI") 
				{
					if (buffer.ReadString(28, 4) == "IHDR" && buffer.Size() >= 40) 
					{
						width = buffer.ReadU32BE(32);
						height = buffer.ReadU32BE(36);
						return true;
					}
				}

				return false;
			}),

		///////////////////////// PSD /////////////////////////
		IIDetector(IIFormat::II_FORMAT_PSD, "psd", "psd", "image/psd",
			[](size_t length, IIReadInterface& ri, int64_t& width, int64_t& height, std::vector<std::array<int64_t, 2>>& entrySizes) -> bool
			{
				if (length < 22) return false;
				auto buffer = ri.ReadBuffer(0, 22);
				if (!buffer.Cmp(0, 6, "8BPS\x00\x01")) return false;

				height = buffer.ReadU32BE(14);
				width = buffer.ReadU32BE(18);

				return true;
			}),

		///////////////////////// TIFF /////////////////////////
		// https://www.fileformat.info/format/tiff/corion.htm
		IIDetector(IIFormat::II_FORMAT_TIFF, "tif", "tiff", "image/tiff",
			[](size_t length, IIReadInterface& ri, int64_t& width, int64_t& height, std::vector<std::array<int64_t, 2>>& entrySizes) -> bool 
			{
				if (length < 8) return false;
				auto buffer = ri.ReadBuffer(0, 8);
				if (!buffer.CmpAnyOf(0, 4, {"\x49\x49\x2A\x00", "\x4D\x4D\x00\x2A"})) return false;

				bool swapEndian = buffer[0] == 0x4D;

				auto offset = buffer.ReadInt<uint32_t>(4, swapEndian);
				if (length < offset + 2) return false;

				buffer = ri.ReadBuffer(offset, 2);

				const auto numEntry = buffer.ReadInt<uint16_t>(0, swapEndian);
				offset += 2;

				for (uint16_t i = 0; i < numEntry && length >= offset + 12 && (width == -1 || height == -1); ++i, offset += 12)
				{
					buffer = ri.ReadBuffer(offset, 12);

					const auto tag = buffer.ReadInt<uint16_t>(0, swapEndian);
					const auto type = buffer.ReadInt<uint16_t>(2, swapEndian);

					if (tag == 256)  // Found ImageWidth entry
					{
						if (type == 3)
						{
							width = buffer.ReadInt<uint16_t>(8, swapEndian);
						}
						else if (type == 4)
						{
							width = buffer.ReadInt<uint32_t>(8, swapEndian);
						}
					}
					else if (tag == 257) // Found ImageHeight entry
					{
						if (type == 3) 
						{
							height = buffer.ReadInt<uint16_t>(8, swapEndian);
						}
						else if (type == 4) 
						{
							height = buffer.ReadInt<uint32_t>(8, swapEndian);
						}
					}
				}
				return width != -1 && height != -1;
			}),

		///////////////////////// WEBP /////////////////////////
		// https://developers.google.com/speed/webp/docs/riff_container
				IIDetector(IIFormat::II_FORMAT_WEBP, "webp", "webp", "image/webp",
					[](size_t length, IIReadInterface& ri, int64_t& width, int64_t& height, std::vector<std::array<int64_t, 2>>& entrySizes) -> bool
					{
						if (length < 16) return false;
						auto buffer = ri.ReadBuffer(0, std::min<size_t>(length, 30));
						if (!buffer.Cmp(0, 4, "RIFF") || !buffer.Cmp(8, 4, "WEBP")) return false;
						const std::string type = buffer.ReadString(12, 4);
						if (type == "VP8 " && buffer.Size() >= 30) 
						{
							width = buffer.ReadU16LE(26) & 0x3FFF;
							height = buffer.ReadU16LE(28) & 0x3FFF;
							return true;
						}
						if (type == "VP8L" && buffer.Size() >= 25) 
						{
							const uint32_t n = buffer.ReadU32LE(21);
							width = (n & 0x3FFF) + 1;
							height = ((n >> 14) & 0x3FFF) + 1;
							return true;
						}
						if (type == "VP8X" && buffer.Size() >= 30) 
						{
							const uint8_t extendedHeader = buffer.ReadU8(20);
							const bool validStart = (extendedHeader & 0xc0) == 0;
							const bool validEnd = (extendedHeader & 0x01) == 0;
							if (validStart && validEnd)
							{
								width = (buffer.ReadU32LE(24) & 0x00FFFFFF) + 1;
								height = ((buffer.ReadU32LE(26) & 0xFFFFFF00) >> 8) + 1;
								return true;
							}
							else
							{
								// TODO: Invalid
							}
						}
						return false;
					}),

		///////////////////////// TGA /////////////////////////
		// TODO Not rigorous enough, keep it as last detector
		// https://www.fileformat.info/format/tga/corion.htm
		IIDetector(IIFormat::II_FORMAT_TGA, "tga", "tga", "image/tga",
			[](size_t length, IIReadInterface& ri, int64_t& width, int64_t& height, std::vector<std::array<int64_t, 2>>& entrySizes) -> bool
			{
				if (length < 18) return false;

				auto buffer = ri.ReadBuffer(static_cast<off_t>(length - 18), 18);

				if (buffer.Cmp(0, 18, "TRUEVISION-XFILE.\x00")) 
				{
					if (length < 18 + 16) 
					{
						return false;
					}
					buffer = ri.ReadBuffer(0, 18);
					width = buffer.ReadU16LE(12);
					height = buffer.ReadU16LE(14);
					return true;
				}

				buffer = ri.ReadBuffer(0, 18);

				const uint8_t idLen = buffer.ReadU8(0);
				if (length < static_cast<size_t>(idLen) + 18)
				{
					return false;
				}

				const uint8_t colorMapType = buffer.ReadU8(1);
				const uint8_t imageType = buffer.ReadU8(2);
				const uint16_t firstColorMapEntryIndex = buffer.ReadU16LE(3);
				const uint16_t colorMapLength = buffer.ReadU16LE(5);
				const uint8_t colorMapEntrySize = buffer.ReadU8(7);

				const uint16_t w = buffer.ReadU16LE(12);
				const uint16_t h = buffer.ReadU16LE(14);


				if (colorMapType == 0) 
				{            // no color map
					if (imageType == 0 || imageType == 2 || imageType == 3 || imageType == 10 || imageType == 11 || imageType == 32 || imageType == 33)
					{
						if (firstColorMapEntryIndex == 0 && colorMapLength == 0 && colorMapEntrySize == 0)
						{
							width = w;
							height = h;
							return true;
						}
					}
				}
				else if (colorMapType == 1)  // 256 entry palette
				{
					if (imageType == 1 || imageType == 9)
					{
						width = w;
						height = h;
						return true;
					}
				}

				return false;
			}),
	};

	class ImageInfo
	{
	public:
		ImageInfo() = delete;

		explicit ImageInfo(IIReadInterface& ri, IIFormat likelyFormat = IIFormat::II_FORMAT_UNKNOWN, bool mustBe = false)
		{
			if (likelyFormat != IIFormat::II_FORMAT_UNKNOWN) 
			{
				for (const auto& detector : s_IIDetectors) 
				{
					if (detector.Format == likelyFormat) 
					{
						if (TryDetector(detector, ri)) return;
						break;
					}
				}
				if (mustBe) {
					m_Error = IIErrorCode::II_ERR_UNRECOGNIZED_FORMAT;
					return;
				}
			}

			for (const auto& detector : s_IIDetectors) 
			{
				if (detector.Format == likelyFormat) continue;
				if (TryDetector(detector, ri)) return;
			}

			m_Error = IIErrorCode::II_ERR_UNRECOGNIZED_FORMAT;
		}

		bool TryDetector(const IIDetector& detector, IIReadInterface& ri)
		{
			const bool match = detector.Process(ri.Length(), ri, m_Width, m_Height, m_EntrySizes);
			if (match) 
			{
				m_Format = detector.Format;
				m_Ext = detector.Ext;
				m_FullExt = detector.FullExt;
				m_Mimetype = detector.Mimetype;
				m_Error = m_Width != -1 && m_Height != -1 ? IIErrorCode::II_ERR_OK : IIErrorCode::II_ERR_UNRECOGNIZED_FORMAT;
			}
			return match;
		}

		explicit operator bool() const
		{
			return m_Error == IIErrorCode::II_ERR_OK;
		}

		[[nodiscard]] bool Ok() const
		{
			return m_Error == IIErrorCode::II_ERR_OK;
		}

		[[nodiscard]] IIFormat GetFormat() const
		{
			return m_Format;
		}

		[[nodiscard]] const char* GetExt() const
		{
			return m_Ext;
		}

		[[nodiscard]] const char* GetFullExt() const
		{
			return m_FullExt;
		}

		[[nodiscard]] const char* GetMimetype() const
		{
			return m_Mimetype;
		}

		[[nodiscard]] int64_t GetWidth() const
		{
			return m_Width;
		}

		[[nodiscard]] int64_t GetHeight() const
		{
			return m_Height;
		}

		[[nodiscard]] std::array<int64_t, 2> GetSize() const
		{
			return { m_Width, m_Height };
		}

		[[nodiscard]] const std::vector<std::array<int64_t, 2>>& GetEntrySizes() const
		{
			return m_EntrySizes;
		}

		[[nodiscard]] IIErrorCode GetErrorCode() const
		{
			return m_Error;
		}

		[[nodiscard]] const char* GetErrorMsg() const
		{
			switch (m_Error)
			{
				default:										return "Unknown error";
				case IIErrorCode::II_ERR_OK:					return "Ok";
				case IIErrorCode::II_ERR_UNRECOGNIZED_FORMAT:	return "Unrecognized image format";
			}
		}

	private:
		IIFormat m_Format = IIFormat::II_FORMAT_UNKNOWN;
		const char* m_Ext = "";
		const char* m_FullExt = "";
		const char* m_Mimetype = "";
		int64_t m_Width = -1;
		int64_t m_Height = -1;
		IIErrorCode m_Error = IIErrorCode::II_ERR_OK;
		std::vector<std::array<int64_t, 2>> m_EntrySizes;
	};

	template<typename ReaderType, typename InputType>
	requires ((std::is_same_v<ReaderType, IIFileReader> || std::is_same_v<ReaderType, IIFilePathReader> || 
			  std::is_same_v<ReaderType, IIFileStreamReader> || std::is_same_v<ReaderType, IIRawDataReader>) == true)
	static ImageInfo GetImageInfo(InputType file, IIFormat likelyFormat = IIFormat::II_FORMAT_UNKNOWN, bool mustBe = false) {
		ReaderType fileReader(file);
		const size_t length = fileReader.Size();
		IIReadFunc read = [&](void* buf, off_t offset, size_t size) { fileReader.Read(buf, offset, size); };
		IIReadInterface ri(read, length);
		return ImageInfo(ri, likelyFormat, mustBe);
	}
}
