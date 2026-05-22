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

// Helper: hex string to 4x uint64_t
static void hex_to_u64x4(const std::string& hex, uint64_t* out)
{
    for (int i = 0; i < 4; i++)
        out[i] = std::stoull(hex.substr(i * 16, 16), nullptr, 16);
}

// Helper: 4x uint64_t to hex string
static std::string u64x4_to_hex(uint64_t* in)
{
    char hex[65] = { 0 };
    for (int i = 0; i < 4; i++)
        snprintf(hex + i * 16, 17, "%016llx", in[i]);
    return std::string(hex);
}

// Sign a single message
static py::dict sign_file(std::string message_hex, std::string privkey_hex, std::string k_hex)
{
    uint64_t h_message[4], h_privkey[4], h_k[4];
    uint64_t h_r[4] = { 0 }, h_s[4] = { 0 };

    hex_to_u64x4(message_hex, h_message);
    hex_to_u64x4(privkey_hex, h_privkey);
    hex_to_u64x4(k_hex, h_k);

    SignWrapper_CPU(h_r, h_s, h_message, h_privkey, h_k);

    py::dict result;
    result["r"] = u64x4_to_hex(h_r);
    result["s"] = u64x4_to_hex(h_s);
    return result;
}

// Verify a single signature
static bool verify_file(std::string message_hex, std::string r_hex, std::string s_hex,
    std::string pubkey_x_hex, std::string pubkey_y_hex)
{
    uint64_t h_message[4], h_r[4], h_s[4], h_pubkey_x[4], h_pubkey_y[4];
    uint32_t h_result = 0;

    hex_to_u64x4(message_hex, h_message);
    hex_to_u64x4(r_hex, h_r);
    hex_to_u64x4(s_hex, h_s);
    hex_to_u64x4(pubkey_x_hex, h_pubkey_x);
    hex_to_u64x4(pubkey_y_hex, h_pubkey_y);

    VerifyWrapper_CPU(&h_result, h_r, h_s, h_message, h_pubkey_x, h_pubkey_y);

    return h_result == 1;
}

// Sign a batch of messages
static std::vector<py::dict> sign_batch(
    std::vector<std::string> messages,
    std::vector<std::string> ks,
    std::string privkey_hex,
    uint32_t threads_per_block)
{
    uint32_t num_files = (uint32_t)messages.size();

    std::vector<uint64_t> h_messages(num_files * 4, 0);
    std::vector<uint64_t> h_ks(num_files * 4, 0);
    uint64_t h_privkey[4];

    hex_to_u64x4(privkey_hex, h_privkey);
    for (uint32_t i = 0; i < num_files; i++)
    {
        hex_to_u64x4(messages[i], &h_messages[i * 4]);
        hex_to_u64x4(ks[i], &h_ks[i * 4]);
    }

    std::vector<uint64_t> h_r(num_files * 4, 0);
    std::vector<uint64_t> h_s(num_files * 4, 0);

    SignBatchWrapper_CPU(
        h_r.data(), h_s.data(),
        h_messages.data(),
        h_privkey, h_ks.data(),
        num_files, threads_per_block
    );

    std::vector<py::dict> results;
    for (uint32_t i = 0; i < num_files; i++)
    {
        py::dict d;
        d["r"] = u64x4_to_hex(&h_r[i * 4]);
        d["s"] = u64x4_to_hex(&h_s[i * 4]);
        results.push_back(d);
    }
    return results;
}

// Verify a batch of signatures
static std::vector<bool> verify_batch(
    std::vector<std::string> messages,
    std::vector<std::string> rs,
    std::vector<std::string> ss,
    std::string pubkey_x_hex,
    std::string pubkey_y_hex,
    uint32_t threads_per_block)
{
    uint32_t num_files = (uint32_t)messages.size();

    std::vector<uint64_t> h_messages(num_files * 4, 0);
    std::vector<uint64_t> h_r(num_files * 4, 0);
    std::vector<uint64_t> h_s(num_files * 4, 0);
    uint64_t h_pubkey_x[4], h_pubkey_y[4];

    hex_to_u64x4(pubkey_x_hex, h_pubkey_x);
    hex_to_u64x4(pubkey_y_hex, h_pubkey_y);
    for (uint32_t i = 0; i < num_files; i++)
    {
        hex_to_u64x4(messages[i], &h_messages[i * 4]);
        hex_to_u64x4(rs[i], &h_r[i * 4]);
        hex_to_u64x4(ss[i], &h_s[i * 4]);
    }

    std::vector<uint32_t> h_results(num_files, 0);
    VerifyBatchWrapper_CPU(
        h_results.data(),
        h_r.data(), h_s.data(),
        h_messages.data(),
        h_pubkey_x, h_pubkey_y,
        num_files, threads_per_block
    );

    std::vector<bool> results;
    for (uint32_t i = 0; i < num_files; i++)
        results.push_back(h_results[i] == 1);
    return results;
}

PYBIND11_MODULE(parallelnotary, m)
{
    m.doc() = "ParallelNotary Python bindings";

    m.def("hash_file", &hash_file, "SHA-256 hash a single file's bytes");
    m.def("hash_batch", &hash_batch, "SHA-256 hash a batch of files");
    m.def("sign_file", &sign_file, "ECDSA sign a single message");
    m.def("verify_file", &verify_file, "ECDSA verify a single signature");
    m.def("sign_batch", &sign_batch, "ECDSA batch sign");
    m.def("verify_batch", &verify_batch, "ECDSA batch verify");
}