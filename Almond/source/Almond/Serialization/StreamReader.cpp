#include "alpch.h"
#include "StreamReader.h"

namespace Almond
{
    void StreamReader::ReadBuffer(Buffer& buffer, uint32_t size)
    {
        buffer.Size = size;
        if (size == 0)
        {
            ReadData(reinterpret_cast<char*>(&buffer.Size), sizeof(uint32_t));
        }

        buffer.Allocate(buffer.Size);
        ReadData(static_cast<char*>(buffer.Data), buffer.Size);
    }

    void StreamReader::ReadString(std::string& string)
    {
        size_t size;
        ReadData(reinterpret_cast<char*>(&size), sizeof(size_t));

        string.resize(size);
        ReadData(string.data(), sizeof(char) * size);
    }

}
