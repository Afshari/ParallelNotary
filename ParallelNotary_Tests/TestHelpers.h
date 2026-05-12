#pragma once
#include <string>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

static std::string GetTestDataPath(const std::string& relative_path)
{
    std::string root = fs::current_path()
        .parent_path()
        .parent_path()
        .string();
    return root + "/ParallelNotary_Tests/test_data/" + relative_path;
}

// Helper — creates a temp file with given content, returns its path
static std::string CreateTempFile(const fs::path& dir, const std::string& filename, const std::string& content)
{
    fs::path filepath = dir / filename;
    std::ofstream f(filepath, std::ios::binary);
    f << content;
    f.close();
    return filepath.string();
}
