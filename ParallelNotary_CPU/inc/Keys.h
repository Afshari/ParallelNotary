#pragma once
#include <string>
#include <cstdint>

class Keys
{
public:
    // Load keys from a json file
    static void Load(const std::string& filepath);

    // Getters
    static uint64_t* GetPrivateKey();
    static uint64_t* GetPublicKeyX();
    static uint64_t* GetPublicKeyY();

private:
    static uint64_t s_privkey[4];
    static uint64_t s_pubkey_x[4];
    static uint64_t s_pubkey_y[4];
};