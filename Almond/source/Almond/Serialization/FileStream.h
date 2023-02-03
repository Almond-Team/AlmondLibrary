#pragma once

#include "StreamWriter.h"
#include "StreamReader.h"

#include <filesystem>
#include <fstream>

namespace Almond
{
    //==============================================================================
    /// FileStreamWriter
    class FileStreamWriter : public StreamWriter
    {
    public:
        FileStreamWriter(const std::filesystem::path& path);
        FileStreamWriter(const FileStreamWriter&) = delete;
        ~FileStreamWriter();

<<<<<<< HEAD
        [[nodiscard]] bool IsStreamGood() const final { return m_Stream.good(); }
=======
        bool IsStreamGood() const final { return m_Stream.good(); }
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
        uint64_t GetStreamPosition() final { return m_Stream.tellp(); }
        void SetStreamPosition(uint64_t position) final { m_Stream.seekp(position); }
        bool WriteData(const char* data, size_t size) final;

    private:
        std::filesystem::path m_Path;
        std::ofstream m_Stream;
    };

    //==============================================================================
    /// FileStreamReader
    class FileStreamReader : public StreamReader
<<<<<<< HEAD
	{
	public:
		FileStreamReader(const std::filesystem::path& path);
		FileStreamReader(const FileStreamReader&) = delete;
		~FileStreamReader();

		bool IsStreamGood() const final { return m_Stream.good(); }
		uint64_t GetStreamPosition() final { return m_Stream.tellg(); }
		void SetStreamPosition(uint64_t position) final { m_Stream.seekg(position); }
		bool ReadData(char* destination, size_t size) final;

	private:
		std::filesystem::path m_Path;
		std::ifstream m_Stream;
	};
=======
    {
    public:
        FileStreamReader(const std::filesystem::path& path);
        FileStreamReader(const FileStreamReader&) = delete;
        ~FileStreamReader();

        bool IsStreamGood() const final { return m_Stream.good(); }
        uint64_t GetStreamPosition() final { return m_Stream.tellg(); }
        void SetStreamPosition(uint64_t position) final { m_Stream.seekg(position); }
        bool ReadData(char* destination, size_t size) final;

    private:
        std::filesystem::path m_Path;
        std::ifstream m_Stream;
    };
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

}
