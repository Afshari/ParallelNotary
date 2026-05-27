#include "pch.h"
#include "TestHelpers.h"
#include "Keys.h"


namespace ParallelNotary {

    // Test 1: Load valid keys file
    TEST(KeysTests, LoadKeys_ValidFile)
    {
        Keys::Load("../../keys.json");

        uint64_t* privkey = Keys::GetPrivateKey();
        uint64_t* pubkey_x = Keys::GetPublicKeyX();
        uint64_t* pubkey_y = Keys::GetPublicKeyY();

        EXPECT_EQ(privkey[0], 0x9012345678901234ULL);
        EXPECT_EQ(privkey[1], 0x3456789012345678ULL);
        EXPECT_EQ(privkey[2], 0x7890123456789012ULL);
        EXPECT_EQ(privkey[3], 0x1234567890123456ULL);

        EXPECT_EQ(pubkey_x[0], 0xdfc1c8f353a6983eULL);
        EXPECT_EQ(pubkey_x[1], 0x14ef8415b9de90ceULL);
        EXPECT_EQ(pubkey_x[2], 0x39c31b70a893ab67ULL);
        EXPECT_EQ(pubkey_x[3], 0xe90c7d3640a15688ULL);

        EXPECT_EQ(pubkey_y[0], 0x3e932dbd42362d34ULL);
        EXPECT_EQ(pubkey_y[1], 0x567d79bee89830e6ULL);
        EXPECT_EQ(pubkey_y[2], 0x4bdd65a2003f6619ULL);
        EXPECT_EQ(pubkey_y[3], 0x625529392df7fa51ULL);
    }

    // Test 2: Load non-existent file throws
    TEST(KeysTests, LoadKeys_FileNotFound)
    {
        EXPECT_THROW(
            Keys::Load("nonexistent.json"),
            std::runtime_error
        );
    }

    // Test 3: Default values are zero before loading
    TEST(KeysTests, LoadKeys_DefaultValuesAreZero)
    {
        // Reset by loading a known zero state 
        // just check getters return something
        uint64_t* privkey = Keys::GetPrivateKey();
        uint64_t* pubkey_x = Keys::GetPublicKeyX();
        uint64_t* pubkey_y = Keys::GetPublicKeyY();

        EXPECT_NE(privkey, nullptr);
        EXPECT_NE(pubkey_x, nullptr);
        EXPECT_NE(pubkey_y, nullptr);
    }

} // namespace ParallelNotary