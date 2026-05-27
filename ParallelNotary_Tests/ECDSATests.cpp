#include "pch.h"
#include "cpu/GPUMath.h"

namespace ParallelNotary {
    TEST(ECDSATests, SignAndVerify)
    {
        // Known test vector
        uint64_t h_privkey[4] = {
            0x9012345678901234ULL,
            0x3456789012345678ULL,
            0x7890123456789012ULL,
            0x1234567890123456ULL
        };
        uint64_t h_message[4] = {
            0xabcdef0123456789ULL,
            0xabcdef0123456789ULL,
            0xabcdef0123456789ULL,
            0xabcdef0123456789ULL
        };
        uint64_t h_k[4] = {
            0x0fedcba987654321ULL,
            0x0fedcba987654321ULL,
            0x0fedcba987654321ULL,
            0x0fedcba987654321ULL
        };
        uint64_t h_pubkey_x[4] = {
            0xdfc1c8f353a6983eULL,
            0x14ef8415b9de90ceULL,
            0x39c31b70a893ab67ULL,
            0xe90c7d3640a15688ULL
        };
        uint64_t h_pubkey_y[4] = {
            0x3e932dbd42362d34ULL,
            0x567d79bee89830e6ULL,
            0x4bdd65a2003f6619ULL,
            0x625529392df7fa51ULL
        };

        // Expected r and s
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        uint64_t h_s[4] = { 0, 0, 0, 0 };

        // Sign
        SignWrapper_CPU(h_r, h_s, h_message, h_privkey, h_k);

        EXPECT_EQ(h_r[0], 0x98a4d3f423857b62ULL);
        EXPECT_EQ(h_r[1], 0xc241d0bb727d1c20ULL);
        EXPECT_EQ(h_r[2], 0xa5e5e2f3b4d7dcb5ULL);
        EXPECT_EQ(h_r[3], 0xfd1b7de8c449eecdULL);

        EXPECT_EQ(h_s[0], 0xae7e12faa69ca8a6ULL);
        EXPECT_EQ(h_s[1], 0x0b3e0f9211d2a7e7ULL);
        EXPECT_EQ(h_s[2], 0xaffbe437bdb90b7eULL);
        EXPECT_EQ(h_s[3], 0xf45880469cb72fc7ULL);
    }

    TEST(ECDSATests, Verify)
    {
        uint64_t h_r[4] = {
            0x98a4d3f423857b62ULL,
            0xc241d0bb727d1c20ULL,
            0xa5e5e2f3b4d7dcb5ULL,
            0xfd1b7de8c449eecdULL
        };
        uint64_t h_s[4] = {
            0xae7e12faa69ca8a6ULL,
            0x0b3e0f9211d2a7e7ULL,
            0xaffbe437bdb90b7eULL,
            0xf45880469cb72fc7ULL
        };
        uint64_t h_message[4] = {
            0xabcdef0123456789ULL,
            0xabcdef0123456789ULL,
            0xabcdef0123456789ULL,
            0xabcdef0123456789ULL
        };
        uint64_t h_pubkey_x[4] = {
            0xdfc1c8f353a6983eULL,
            0x14ef8415b9de90ceULL,
            0x39c31b70a893ab67ULL,
            0xe90c7d3640a15688ULL
        };
        uint64_t h_pubkey_y[4] = {
            0x3e932dbd42362d34ULL,
            0x567d79bee89830e6ULL,
            0x4bdd65a2003f6619ULL,
            0x625529392df7fa51ULL
        };

        uint32_t h_result = 0;
        VerifyWrapper_CPU(&h_result, h_r, h_s, h_message, h_pubkey_x, h_pubkey_y);
        EXPECT_EQ(h_result, 1U);
    }

    TEST(ECDSATests, VerifyInvalidSignature)
    {
        // Tamper with s � should fail
        uint64_t h_r[4] = {
            0x98a4d3f423857b62ULL,
            0xc241d0bb727d1c20ULL,
            0xa5e5e2f3b4d7dcb5ULL,
            0xfd1b7de8c449eecdULL
        };
        uint64_t h_s[4] = {
            0xae7e12faa69ca8a7ULL,  // tampered!
            0x0b3e0f9211d2a7e7ULL,
            0xaffbe437bdb90b7eULL,
            0xf45880469cb72fc7ULL
        };
        uint64_t h_message[4] = {
            0xabcdef0123456789ULL,
            0xabcdef0123456789ULL,
            0xabcdef0123456789ULL,
            0xabcdef0123456789ULL
        };
        uint64_t h_pubkey_x[4] = {
            0xdfc1c8f353a6983eULL,
            0x14ef8415b9de90ceULL,
            0x39c31b70a893ab67ULL,
            0xe90c7d3640a15688ULL
        };
        uint64_t h_pubkey_y[4] = {
            0x3e932dbd42362d34ULL,
            0x567d79bee89830e6ULL,
            0x4bdd65a2003f6619ULL,
            0x625529392df7fa51ULL
        };

        uint32_t h_result = 1;
        VerifyWrapper_CPU(&h_result, h_r, h_s, h_message, h_pubkey_x, h_pubkey_y);
        EXPECT_EQ(h_result, 0U);
    }

} // namespace ParallelNotary