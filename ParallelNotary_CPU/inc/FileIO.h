#pragma once
#include <vector>
#include <string>
#include <cstdint>

class FileIO
{
public:
    // Read raw bytes from a file
    // Returns empty vector if file not found or exceeds max_file_size
    static std::vector<uint8_t> ReadFile(const std::string& filepath, uint64_t max_file_size);

    // Write raw bytes to a file
    // Returns true on success, false on error
    static bool WriteFile(const std::string& filepath, const std::vector<uint8_t>& data);

    // Check if file exists
    static bool FileExists(const std::string& filepath);

    // Get file size in bytes
    static uint64_t FileSize(const std::string& filepath);
};