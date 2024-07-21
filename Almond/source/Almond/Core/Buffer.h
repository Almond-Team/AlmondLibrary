#pragma once

#include "Almond/Core/Assert.h"

namespace Almond {

	struct Buffer
	{
		void* Data;
		uint64_t Size;

		Buffer()
			: Data(nullptr), Size(0)
		{
		}

		Buffer(const void* data, const uint64_t size = 0)
			: Data(const_cast<void*>(data)), Size(size)
		{
		}

		static Buffer Copy(const Buffer& other)
		{
			Buffer buffer;
			buffer.Allocate(other.Size);
			memcpy(buffer.Data, other.Data, other.Size);
			return buffer;
		}

		static Buffer Copy(const void* data, const uint64_t size)
		{
			Buffer buffer;
			buffer.Allocate(size);
			memcpy(buffer.Data, data, size);
			return buffer;
		}

		void Allocate(const uint64_t size)
		{
			delete[] static_cast<byte*>(Data);
			Data = nullptr;

			if (size == 0)
				return;

			Data = hnew byte[size];
			Size = size;
		}

		void Release()
		{
			delete[] static_cast<byte*>(Data);
			Data = nullptr;
			Size = 0;
		}

		void ZeroInitialize() const
		{
			if (Data)
				memset(Data, 0, Size);
		}

		template<typename T>
		T& Read(const uint64_t offset = 0)
		{
			return *(T*)(static_cast<byte*>(Data) + offset);
		}

		template<typename T>
		const T& Read(const uint64_t offset = 0) const
		{
			return *(T*)(static_cast<byte*>(Data) + offset);
		}

		byte* ReadBytes(const uint64_t size, const uint64_t offset) const
		{
			AL_CORE_ASSERT(offset + size <= Size, "Buffer overflow!");
			auto buffer = hnew byte[size];
			memcpy(buffer, static_cast<byte*>(Data) + offset, size);
			return buffer;
		}
				
		void Write(const void* data, const uint64_t size, const uint64_t offset = 0) const
		{
			AL_CORE_ASSERT(offset + size <= Size, "Buffer overflow!");
			memcpy(static_cast<byte*>(Data) + offset, data, size);
		}

		explicit operator bool() const
		{
			return static_cast<bool>(Data);
		}

		byte& operator[](const int index)
		{
			return static_cast<byte*>(Data)[index];
		}

		byte operator[](const int index) const
		{
			return static_cast<byte*>(Data)[index];
		}

		template<typename T>
		T* As() const
		{
			return (T*)Data;
		}

		uint64_t GetSize() const { return Size; }
	};

	struct BufferSafe : Buffer
	{
		~BufferSafe()
		{
			Release();
		}

		static BufferSafe Copy(const void* data, uint64_t size)
		{
			BufferSafe buffer;
			buffer.Allocate(size);
			memcpy(buffer.Data, data, size);
			return buffer;
		}
	};
}
