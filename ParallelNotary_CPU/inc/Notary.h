#pragma once
#include <string>
#include <cstdint>

class Notary
{
public:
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
};