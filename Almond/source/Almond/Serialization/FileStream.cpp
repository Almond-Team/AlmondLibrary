#include "alpch.h"
#include "FileStream.h"

namespace Almond
{
    //==============================================================================
    /// FileStreamWriter
    FileStreamWriter::FileStreamWriter(const std::filesystem::path& path)
        : m_Path(path)
    {
        m_Stream = std::ofstream(path, std::ifstream::out | std::ifstream::binary);
    }

    FileStreamWriter::~FileStreamWriter()
    {
        m_Stream.close();
    }

    bool FileStreamWriter::WriteData(const char* data, size_t size)
    {
        m_Stream.write(data, static_cast<std::streamsize>(size));
        return true;
    }

    //==============================================================================
    /// FileStreamReader
    FileStreamReader::FileStreamReader(const std::filesystem::path& path)
        : m_Path(path)
    {
        m_Stream = std::ifstream(path, std::ifstream::in | std::ifstream::binary);
    }

    FileStreamReader::~FileStreamReader()
    {
        m_Stream.close();
    }

    bool FileStreamReader::ReadData(char* destination, size_t size)
    {
<<<<<<< HEAD
        m_Stream.read(destination, size);
=======
        m_Stream.read(destination, static_cast<std::streamsize>(size));
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
        return true;
    }

}

