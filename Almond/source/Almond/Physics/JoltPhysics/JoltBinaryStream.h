#pragma once

#include "Almond/Core/Buffer.h"

#include <Jolt/Core/StreamIn.h>
#include <Jolt/Core/StreamOut.h>

namespace Almond
{
    class JoltBinaryStreamReader : public JPH::StreamIn
    {
    public:
        JoltBinaryStreamReader(const Buffer& buffer)
            : m_Buffer(&buffer)
        {
        }

        ~JoltBinaryStreamReader() override
        {
            m_Buffer = nullptr;
            m_ReadBytes = 0;
        }

        void ReadBytes(void* outData, size_t inNumBytes) override
        {
            memcpy(outData, static_cast<byte*>(m_Buffer->Data) + m_ReadBytes, inNumBytes);
            m_ReadBytes += inNumBytes;
        }

        bool IsEOF() const override { return m_Buffer == nullptr || m_ReadBytes > m_Buffer->Size; }

        bool IsFailed() const override
        {
            return m_Buffer == nullptr || m_Buffer->Data == nullptr || m_Buffer->Size == 0;
        }

    private:
        const Buffer* m_Buffer = nullptr;
        size_t m_ReadBytes = 0;
    };

    class JoltBinaryStreamWriter : public JPH::StreamOut
    {
    public:
        void WriteBytes(const void* inData, size_t inNumBytes) override
        {
            size_t currentOffset = m_TempBuffer.size();
            m_TempBuffer.resize(currentOffset + inNumBytes);
            memcpy(m_TempBuffer.data() + currentOffset, inData, inNumBytes);
        }

        bool IsFailed() const override { return false; }

        Buffer ToBuffer() const
        {
            return Buffer::Copy(m_TempBuffer.data(), static_cast<uint32_t>(m_TempBuffer.size()));
        }

    private:
        std::vector<byte> m_TempBuffer;
    };
}
