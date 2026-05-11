#include "Notary.h"
#include "FileIO.h"
#include "cpu/GPUMath.h"

bool Notary::SignFile(const std::string& filepath,
    uint64_t* h_privkey,
    uint64_t* h_k,
    uint64_t* h_r,
    uint64_t* h_s)
{
    // Step 1: Read file on CPU
    std::vector<uint8_t> data = FileIO::ReadFile(filepath);
    if (data.empty())
        return false;

    // Step 2: Hash on GPU
    uint64_t h_hash[4] = { 0, 0, 0, 0 };
    SHA256HashWrapper_CPU(data.data(), data.size(), h_hash);

    // Step 3: Sign on GPU
    SignWrapper_CPU(h_r, h_s, h_hash, h_privkey, h_k);

    return true;
}

bool Notary::VerifyFile(const std::string& filepath,
    uint64_t* h_pubkey_x,
    uint64_t* h_pubkey_y,
    uint64_t* h_r,
    uint64_t* h_s)
{
    // Step 1: Read file on CPU
    std::vector<uint8_t> data = FileIO::ReadFile(filepath);
    if (data.empty())
        return false;

    // Step 2: Hash on GPU
    uint64_t h_hash[4] = { 0, 0, 0, 0 };
    SHA256HashWrapper_CPU(data.data(), data.size(), h_hash);

    // Step 3: Verify on GPU
    uint32_t h_result = 0;
    VerifyWrapper_CPU(&h_result, h_r, h_s, h_hash, h_pubkey_x, h_pubkey_y);

    return h_result == 1;
}
