#pragma once

#include "Almond/Core/Base.h"

namespace Almond {

	struct Buffer
	{
		void* Data;
		uint32_t Size;

		Buffer() : Data(nullptr), Size(0) {}

		Buffer(void* data, uint32_t size) : Data(data), Size(size) {}

		static Buffer Copy(const void* data, uint32_t size)
		{
			Buffer buffer;
			buffer.Allocate(size);
			memcpy(buffer.Data, data, size);
			return buffer;
		}

		void Allocate(uint32_t size)
		{
			delete[] static_cast<byte*>(Data);
			Data = nullptr;

			if (size == 0) return;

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
			{
				memset(Data, 0, Size);
			}
		}

		template<typename T>
		T& Read(uint32_t offset = 0)
		{
			return *(T*)(static_cast<byte*>(Data) + offset);
		}

		[[nodiscard]] byte* ReadBytes(uint32_t size, uint32_t offset) const
		{
			AL_CORE_ASSERT(offset + size <= Size, "Buffer overflow!");
			const auto buffer = hnew byte[size];
			memcpy(buffer, static_cast<byte*>(Data) + offset, size);
			return buffer;
		}

		void Write(const void* data, uint32_t size, uint32_t offset = 0) const
		{
			AL_CORE_ASSERT(offset + size <= Size, "Buffer overflow!");
			memcpy(static_cast<byte*>(Data) + offset, data, size);
		}

		operator bool() const
		{
			return Data;
		}

		byte& operator[](int index)
		{
			return static_cast<byte*>(Data)[index];
		}

		byte operator[](int index) const
		{
			return static_cast<byte*>(Data)[index];
		}

		template<typename T>
		T* As() const
		{
			return (T*)Data;
		}

		[[nodiscard]] uint32_t GetSize() const { return Size; }
	};

	struct BufferSafe : public Buffer
	{
		~BufferSafe()
		{
			Release();
		}

		static BufferSafe Copy(const void* data, uint32_t size)
		{
			BufferSafe buffer;
			buffer.Allocate(size);
			memcpy(buffer.Data, data, size);
			return buffer;
		}
	};
}