#pragma once
#include <string>
#include <filesystem>

static std::string GetTestDataPath(const std::string& relative_path)
{
    std::string root = std::filesystem::current_path()
        .parent_path()
        .parent_path()
        .string();
    return root + "/ParallelNotary_Tests/test_data/" + relative_path;
}