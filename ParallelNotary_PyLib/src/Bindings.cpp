#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "cpu/GPUMath.h"

namespace py = pybind11;

// Hash a single file's bytes
static std::string hash_file(py::bytes data)
{
    std::string buf(data);
    uint64_t h_hash[4] = { 0, 0, 0, 0 };

    SHA256HashWrapper_CPU(
        reinterpret_cast<uint8_t*>(buf.data()),
        buf.size(),
        h_hash
    );

    // Convert to hex string directly
    char hex[65] = { 0 };
    for (int i = 0; i < 4; i++)
        snprintf(hex + i * 16, 17, "%016llx", h_hash[i]);

    return std::string(hex);
}

// Hash a batch of files
static std::vector<std::string> hash_batch(std::vector<py::bytes> files, uint32_t threads_per_block)
{
    std::vector<std::vector<uint8_t>> inputs;
    for (auto& f : files)
    {
        std::string buf(f);
        inputs.push_back(std::vector<uint8_t>(buf.begin(), buf.end()));
    }

    std::vector<uint64_t> h_hashes(files.size() * 4, 0);
    SHA256BatchWrapper_CPU(inputs, h_hashes.data(), (uint32_t)files.size(), threads_per_block);

    std::vector<std::string> results;
    for (size_t i = 0; i < files.size(); i++)
    {
        char hex[65] = { 0 };
        for (int j = 0; j < 4; j++)
            snprintf(hex + j * 16, 17, "%016llx", h_hashes[i * 4 + j]);
        results.push_back(std::string(hex));
    }

    return results;
}

PYBIND11_MODULE(parallelnotary, m)
{
    m.doc() = "ParallelNotary Python bindings";

    m.def("hash_file", &hash_file, "SHA-256 hash a single file's bytes");
    m.def("hash_batch", &hash_batch, "SHA-256 hash a batch of files");
}