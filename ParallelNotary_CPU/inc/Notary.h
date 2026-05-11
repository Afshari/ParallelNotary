#pragma once
#include <string>
#include <cstdint>
#include "FileTask.h"
#include "Config.h"

class Notary
{
public:

    // Config
    static void SetConfig(const Config& config);
    static const Config& GetConfig();

    // Read file, hash on GPU, sign on GPU
    // Returns false if file not found or too large
    static bool SignFile(const std::string& filepath,
        uint64_t* h_privkey,
        uint64_t* h_k,
        uint64_t* h_r,
        uint64_t* h_s);

    // Read file, hash on GPU, verify on GPU
    // Returns true if signature is valid
    static bool VerifyFile(const std::string& filepath,
        uint64_t* h_pubkey_x,
        uint64_t* h_pubkey_y,
        uint64_t* h_r,
        uint64_t* h_s);

    // Batch operations
    static std::vector<FileTask> SignBatch(
        const std::vector<std::string>& filepaths,
        uint64_t* h_privkey,
        uint64_t* h_k);

    static std::vector<FileTask> VerifyBatch(
        std::vector<FileTask>& tasks,
        uint64_t* h_pubkey_x,
        uint64_t* h_pubkey_y);
private:
    static Config s_config;
};