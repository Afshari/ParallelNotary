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

std::vector<FileTask> Notary::SignBatch(
    const std::vector<std::string>& filepaths,
    uint64_t* h_privkey,
    uint64_t* h_k)
{
    std::vector<FileTask> tasks;

    for (const auto& filepath : filepaths)
    {
        FileTask task;
        task.filepath = filepath;

        // Step 1: Read file
        task.data = FileIO::ReadFile(filepath);
        if (task.data.empty())
        {
            task.status = FileTaskStatus::FileReadError;
            tasks.push_back(task);
            continue;
        }

        // Step 2: Hash on GPU
        SHA256HashWrapper_CPU(task.data.data(), task.data.size(), task.hash);

        // Step 3: Sign on GPU
        SignWrapper_CPU(task.r, task.s, task.hash, h_privkey, h_k);

        task.status = FileTaskStatus::Success;
        tasks.push_back(task);
    }

    return tasks;
}

std::vector<FileTask> Notary::VerifyBatch(
    std::vector<FileTask>& tasks,
    uint64_t* h_pubkey_x,
    uint64_t* h_pubkey_y)
{
    for (auto& task : tasks)
    {
        if (task.status != FileTaskStatus::Success)
            continue;

        // Re-read file
        task.data = FileIO::ReadFile(task.filepath);
        if (task.data.empty())
        {
            task.status = FileTaskStatus::FileReadError;
            continue;
        }

        // Re-hash on GPU
        SHA256HashWrapper_CPU(task.data.data(), task.data.size(), task.hash);

        // Verify on GPU
        VerifyWrapper_CPU(&task.verify_result, task.r, task.s,
            task.hash, h_pubkey_x, h_pubkey_y);

        if (task.verify_result != 1)
            task.status = FileTaskStatus::VerifyError;
    }

    return tasks;
}