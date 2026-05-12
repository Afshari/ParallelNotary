#pragma once
#include <string>
#include <cstdint>

struct Config
{
    // File settings
    uint64_t max_file_size;

    // Batch settings
    uint32_t batch_size;

    // GPU settings
    uint32_t threads_per_block;

    // Paths
    std::string test_data_dir;
    std::string output_dir;
    std::string input_dir;

    // Load config from json file
    // Throws std::runtime_error if file not found or invalid
    static Config Load(const std::string& filepath);

    // Default config
    static Config Default();
};