#include "FileIO.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace fs = std::filesystem;

std::vector<uint8_t> FileIO::ReadFile(const std::string& filepath,
    uint64_t max_file_size)
{
    if (!fs::exists(filepath))
        return {};

    if (FileSize(filepath) > max_file_size)
        return {};

    uint64_t size = fs::file_size(filepath);

    std::vector<uint8_t> buffer(size);

    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open())
        return {};

    file.read(reinterpret_cast<char*>(buffer.data()), size);
    return buffer;
}

bool FileIO::WriteFile(const std::string& filepath, const std::vector<uint8_t>& data)
{
    std::ofstream file(filepath, std::ios::binary);
    if (!file.is_open())
        return false;

    file.write(reinterpret_cast<const char*>(data.data()), data.size());
    return file.good();
}

bool FileIO::FileExists(const std::string& filepath)
{
    return fs::exists(filepath);
}

uint64_t FileIO::FileSize(const std::string& filepath)
{
    if (!fs::exists(filepath))
        return 0;
    return fs::file_size(filepath);
}