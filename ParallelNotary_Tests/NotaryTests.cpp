#include "pch.h"
#include "cpu/GPUMath.h"
#include "TestHelpers.h"
#include "Notary.h"

namespace ParallelNotary {

    // Known keys from ECDSATests
    static uint64_t privkey[4] = {
        0x9012345678901234ULL,
        0x3456789012345678ULL,
        0x7890123456789012ULL,
        0x1234567890123456ULL
    };

    static uint64_t h_k[4] = {
        0x0fedcba987654321ULL,
        0x0fedcba987654321ULL,
        0x0fedcba987654321ULL,
        0x0fedcba987654321ULL
    };

    static uint64_t pubkey_x[4] = {
        0xdfc1c8f353a6983eULL,
        0x14ef8415b9de90ceULL,
        0x39c31b70a893ab67ULL,
        0xe90c7d3640a15688ULL
    };

    static uint64_t pubkey_y[4] = {
        0x3e932dbd42362d34ULL,
        0x567d79bee89830e6ULL,
        0x4bdd65a2003f6619ULL,
        0x625529392df7fa51ULL
    };

    TEST(NotaryTests, SignFile_ReturnsTrue)
    {
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        uint64_t h_s[4] = { 0, 0, 0, 0 };

        bool result = Notary::SignFile(
            GetTestDataPath("hash/test_receipt.txt"),
            privkey, h_k, h_r, h_s);

        EXPECT_TRUE(result);

        // r and s should not be zero
        EXPECT_NE(h_r[0], 0ULL);
        EXPECT_NE(h_s[0], 0ULL);
    }

    TEST(NotaryTests, SignAndVerifyFile)
    {
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        uint64_t h_s[4] = { 0, 0, 0, 0 };

        // Sign
        bool signed_ok = Notary::SignFile(
            GetTestDataPath("hash/test_receipt.txt"),
            privkey, h_k, h_r, h_s);
        ASSERT_TRUE(signed_ok);

        // Verify
        bool verified = Notary::VerifyFile(
            GetTestDataPath("hash/test_receipt.txt"),
            pubkey_x, pubkey_y, h_r, h_s);
        EXPECT_TRUE(verified);
    }

    TEST(NotaryTests, SignFile_NotFound)
    {
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        uint64_t h_s[4] = { 0, 0, 0, 0 };

        bool result = Notary::SignFile(
            GetTestDataPath("hash/nonexistent.txt"),
            privkey, h_k, h_r, h_s);

        EXPECT_FALSE(result);
    }

    TEST(NotaryTests, VerifyFile_TamperedFile)
    {
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        uint64_t h_s[4] = { 0, 0, 0, 0 };

        // Sign original file
        Notary::SignFile(
            GetTestDataPath("hash/test_receipt.txt"),
            privkey, h_k, h_r, h_s);

        // Verify with different file - should fail
        bool verified = Notary::VerifyFile(
            GetTestDataPath("hash/test_invoice.bin"),
            pubkey_x, pubkey_y, h_r, h_s);

        EXPECT_FALSE(verified);
    }

} // namespace ParallelNotary