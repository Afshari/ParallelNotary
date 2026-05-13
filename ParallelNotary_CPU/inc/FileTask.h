#pragma once
#include <string>
#include <vector>
#include <cstdint>

enum class FileTaskStatus
{
    Pending,
    FileReadError,
    HashError,
    SignError,
    VerifyError,
    Success
};

struct FileTask
{
    // Input
    std::string filepath;

    // File data
    std::vector<uint8_t> data;

    // Random k for signing
    uint64_t k[4] = { 0, 0, 0, 0 };

    // Hash output
    uint64_t hash[4] = { 0, 0, 0, 0 };

    // Signature
    uint64_t r[4] = { 0, 0, 0, 0 };
    uint64_t s[4] = { 0, 0, 0, 0 };

    // Verification result
    uint32_t verify_result = 0;

    // Status
    FileTaskStatus status = FileTaskStatus::Pending;
};