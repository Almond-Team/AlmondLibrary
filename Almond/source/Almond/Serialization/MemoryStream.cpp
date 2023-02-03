#include "alpch.h"
#include "MemoryStream.h"

namespace Almond
{
    //==============================================================================
    /// MemoryStreamWriter
    MemoryStreamWriter::MemoryStreamWriter(Buffer& buffer, size_t size)
        : m_Buffer(buffer)
    {
        if (size > buffer.Size)
            buffer.Allocate(size);
    }

    bool MemoryStreamWriter::WriteData(const char* data, size_t size)
    {
        if (m_WritePos + size > m_Buffer.Size) return false;

        m_Buffer.Write(data, size, m_WritePos);
        return true;
    }

    //==============================================================================
    /// MemoryStreamReader
    MemoryStreamReader::MemoryStreamReader(const Buffer& buffer)
        : m_Buffer(buffer)
    {
    }

    bool MemoryStreamReader::ReadData(char* destination, size_t size)
    {
        if (m_ReadPos + size > m_Buffer.Size) return false;

        memcpy(destination, static_cast<char*>(m_Buffer.Data) + m_ReadPos, size);
        return true;
    }

<<<<<<< HEAD
} 
=======
} // namespace Hazel
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
