#include "Notary.h"
#include "FileIO.h"
#include "cpu/GPUMath.h"

// Initialize static member with default config
Config Notary::s_config = Config::Default();

void Notary::SetConfig(const Config& config) {
    s_config = config;
}

const Config& Notary::GetConfig() {
    return s_config;
}


bool Notary::SignFile(const std::string& filepath,
    uint64_t* h_privkey,
    uint64_t* h_k,
    uint64_t* h_r,
    uint64_t* h_s)
{
    // Step 1: Read file on CPU
    std::vector<uint8_t> data = FileIO::ReadFile(filepath, Notary::GetConfig().max_file_size);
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
    std::vector<uint8_t> data = FileIO::ReadFile(filepath, Notary::GetConfig().max_file_size);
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
    std::vector<std::vector<uint8_t>> valid_inputs;
    std::vector<int> valid_indices;

    // Step 1: Read all files on CPU
    for (int i = 0; i < filepaths.size(); i++)
    {
        FileTask task;
        task.filepath = filepaths[i];
        task.data = FileIO::ReadFile(filepaths[i], Notary::GetConfig().max_file_size);

        if (task.data.empty())
            task.status = FileTaskStatus::FileReadError;
        else
        {
            task.status = FileTaskStatus::Pending;
            valid_inputs.push_back(task.data);
            valid_indices.push_back(i);
        }

        tasks.push_back(task);
    }

    if (valid_inputs.empty())
        return tasks;

    uint32_t num_valid = valid_inputs.size();

    // Step 2: Batch hash all valid files on GPU
    std::vector<uint64_t> h_hashes(num_valid * 4, 0);
    SHA256BatchWrapper_CPU(valid_inputs, h_hashes.data(), num_valid, Notary::GetConfig().threads_per_block);

    // Copy hashes into tasks
    for (uint32_t i = 0; i < num_valid; i++)
    {
        int task_idx = valid_indices[i];
        tasks[task_idx].hash[0] = h_hashes[i * 4 + 0];
        tasks[task_idx].hash[1] = h_hashes[i * 4 + 1];
        tasks[task_idx].hash[2] = h_hashes[i * 4 + 2];
        tasks[task_idx].hash[3] = h_hashes[i * 4 + 3];
    }

    // Step 3: Batch sign all hashes on GPU
    std::vector<uint64_t> h_r(num_valid * 4, 0);
    std::vector<uint64_t> h_s(num_valid * 4, 0);

    // Build flat messages array
    std::vector<uint64_t> h_messages(num_valid * 4, 0);
    for (uint32_t i = 0; i < num_valid; i++)
    {
        int task_idx = valid_indices[i];
        h_messages[i * 4 + 0] = tasks[task_idx].hash[0];
        h_messages[i * 4 + 1] = tasks[task_idx].hash[1];
        h_messages[i * 4 + 2] = tasks[task_idx].hash[2];
        h_messages[i * 4 + 3] = tasks[task_idx].hash[3];
    }

    SignBatchWrapper_CPU(
        h_r.data(), h_s.data(),
        h_messages.data(),
        h_privkey, h_k,
        num_valid, 
        Notary::GetConfig().threads_per_block);

    // Copy signatures into tasks
    for (uint32_t i = 0; i < num_valid; i++)
    {
        int task_idx = valid_indices[i];
        tasks[task_idx].r[0] = h_r[i * 4 + 0];
        tasks[task_idx].r[1] = h_r[i * 4 + 1];
        tasks[task_idx].r[2] = h_r[i * 4 + 2];
        tasks[task_idx].r[3] = h_r[i * 4 + 3];
        tasks[task_idx].s[0] = h_s[i * 4 + 0];
        tasks[task_idx].s[1] = h_s[i * 4 + 1];
        tasks[task_idx].s[2] = h_s[i * 4 + 2];
        tasks[task_idx].s[3] = h_s[i * 4 + 3];
        tasks[task_idx].status = FileTaskStatus::Success;
    }

    return tasks;
}

std::vector<FileTask> Notary::VerifyBatch(
    std::vector<FileTask>& tasks,
    uint64_t* h_pubkey_x,
    uint64_t* h_pubkey_y)
{
    std::vector<std::vector<uint8_t>> valid_inputs;
    std::vector<int> valid_indices;

    // Step 1: Re-read all files on CPU
    for (int i = 0; i < tasks.size(); i++)
    {
        if (tasks[i].status != FileTaskStatus::Success)
            continue;

        tasks[i].data = FileIO::ReadFile(tasks[i].filepath, Notary::GetConfig().max_file_size);
        if (tasks[i].data.empty())
        {
            tasks[i].status = FileTaskStatus::FileReadError;
            continue;
        }

        valid_inputs.push_back(tasks[i].data);
        valid_indices.push_back(i);
    }

    if (valid_inputs.empty())
        return tasks;

    uint32_t num_valid = valid_inputs.size();

    // Step 2: Batch hash all valid files on GPU
    std::vector<uint64_t> h_hashes(num_valid * 4, 0);
    SHA256BatchWrapper_CPU(valid_inputs, h_hashes.data(), num_valid, Notary::GetConfig().threads_per_block);

    // Step 3: Build flat arrays for verify
    std::vector<uint64_t> h_r(num_valid * 4, 0);
    std::vector<uint64_t> h_s(num_valid * 4, 0);
    std::vector<uint64_t> h_messages(num_valid * 4, 0);

    for (uint32_t i = 0; i < num_valid; i++)
    {
        int task_idx = valid_indices[i];
        h_messages[i * 4 + 0] = h_hashes[i * 4 + 0];
        h_messages[i * 4 + 1] = h_hashes[i * 4 + 1];
        h_messages[i * 4 + 2] = h_hashes[i * 4 + 2];
        h_messages[i * 4 + 3] = h_hashes[i * 4 + 3];
        h_r[i * 4 + 0] = tasks[task_idx].r[0];
        h_r[i * 4 + 1] = tasks[task_idx].r[1];
        h_r[i * 4 + 2] = tasks[task_idx].r[2];
        h_r[i * 4 + 3] = tasks[task_idx].r[3];
        h_s[i * 4 + 0] = tasks[task_idx].s[0];
        h_s[i * 4 + 1] = tasks[task_idx].s[1];
        h_s[i * 4 + 2] = tasks[task_idx].s[2];
        h_s[i * 4 + 3] = tasks[task_idx].s[3];
    }

    // Step 4: Batch verify on GPU
    std::vector<uint32_t> h_results(num_valid, 0);
    VerifyBatchWrapper_CPU(
        h_results.data(),
        h_r.data(), h_s.data(),
        h_messages.data(),
        h_pubkey_x, h_pubkey_y,
        num_valid, 
        Notary::GetConfig().threads_per_block);

    // Copy results into tasks
    for (uint32_t i = 0; i < num_valid; i++)
    {
        int task_idx = valid_indices[i];
        tasks[task_idx].verify_result = h_results[i];
        if (h_results[i] != 1)
            tasks[task_idx].status = FileTaskStatus::VerifyError;
    }

    return tasks;
}