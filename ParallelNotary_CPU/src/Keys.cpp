#include "Keys.h"
#include <boost/json.hpp>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace json = boost::json;

uint64_t Keys::s_privkey[4] = { 0, 0, 0, 0 };
uint64_t Keys::s_pubkey_x[4] = { 0, 0, 0, 0 };
uint64_t Keys::s_pubkey_y[4] = { 0, 0, 0, 0 };

static void ParseHexArray(const json::array& arr, uint64_t* out, int size)
{
    for (int i = 0; i < size; i++)
    {
        std::string hex = std::string(arr[i].as_string());
        out[i] = std::stoull(hex, nullptr, 16);
    }
}

void Keys::Load(const std::string& filepath)
{
    std::ifstream file(filepath);
    if (!file.is_open())
        throw std::runtime_error("Keys file not found: " + filepath);

    std::stringstream buffer;
    buffer << file.rdbuf();

    json::value root = json::parse(buffer.str());

    ParseHexArray(root.at("private_key").as_array(), s_privkey, 4);
    ParseHexArray(root.at("public_key_x").as_array(), s_pubkey_x, 4);
    ParseHexArray(root.at("public_key_y").as_array(), s_pubkey_y, 4);
}

uint64_t* Keys::GetPrivateKey() { return s_privkey; }
uint64_t* Keys::GetPublicKeyX() { return s_pubkey_x; }
uint64_t* Keys::GetPublicKeyY() { return s_pubkey_y; }