#include "pch.h"
#include "cpu/GPUMath.h"

namespace ParallelNotary {

    // Test vector from Python output
    // k = 0x0fedcba9876543210fedcba9876543210fedcba9876543210fedcba987654321
    // Expected r_point from Python Step 2:
    //   rx = 0xfd1b7de8c449eecda5e5e2f3b4d7dcb5c241d0bb727d1c2098a4d3f423857b62
    //   ry = 0xf53e2185247b1ad26f62049a7cf51eca19e071947257b46fc3f8e6374783c59b

    TEST(SignStepTests, Step1_ComputeRPoint)
    {
        uint64_t h_k[4] = {
            0x0fedcba987654321ULL,
            0x0fedcba987654321ULL,
            0x0fedcba987654321ULL,
            0x0fedcba987654321ULL
        };
        uint64_t h_rx[4] = { 0, 0, 0, 0 };
        uint64_t h_ry[4] = { 0, 0, 0, 0 };

        SignStep1Wrapper_CPU(h_rx, h_ry, h_k);

        // Expected rx
        EXPECT_EQ(h_rx[0], 0x98a4d3f423857b62ULL);
        EXPECT_EQ(h_rx[1], 0xc241d0bb727d1c20ULL);
        EXPECT_EQ(h_rx[2], 0xa5e5e2f3b4d7dcb5ULL);
        EXPECT_EQ(h_rx[3], 0xfd1b7de8c449eecdULL);

        // Expected ry
        EXPECT_EQ(h_ry[0], 0xc3f8e6374783c59bULL);
        EXPECT_EQ(h_ry[1], 0x19e071947257b46fULL);
        EXPECT_EQ(h_ry[2], 0x6f62049a7cf51ecaULL);
        EXPECT_EQ(h_ry[3], 0xf53e2185247b1ad2ULL);
    }

    TEST(SignStepTests, Step2_ExtractR)
    {
        // Input: r_point.x from Step 1
        uint64_t h_rx[4] = {
            0x98a4d3f423857b62ULL,
            0xc241d0bb727d1c20ULL,
            0xa5e5e2f3b4d7dcb5ULL,
            0xfd1b7de8c449eecdULL
        };
        uint64_t h_r[4] = { 0, 0, 0, 0 };

        SignStep2Wrapper_CPU(h_r, h_rx);

        // r = r_point.x mod n
        // Since r_point.x < n, r == r_point.x
        EXPECT_EQ(h_r[0], 0x98a4d3f423857b62ULL);
        EXPECT_EQ(h_r[1], 0xc241d0bb727d1c20ULL);
        EXPECT_EQ(h_r[2], 0xa5e5e2f3b4d7dcb5ULL);
        EXPECT_EQ(h_r[3], 0xfd1b7de8c449eecdULL);
    }

    TEST(SignStepTests, Step3_RIsNotZero)
    {
        // Our r from Step 2 � should return 0 (not zero, continue signing)
        uint64_t h_r[4] = {
            0x98a4d3f423857b62ULL,
            0xc241d0bb727d1c20ULL,
            0xa5e5e2f3b4d7dcb5ULL,
            0xfd1b7de8c449eecdULL
        };
        uint32_t h_result = 99;

        SignStep3Wrapper_CPU(&h_result, h_r);

        EXPECT_EQ(h_result, 0U);  // 0 = r is not zero, continue
    }

    TEST(SignStepTests, Step3_RIsZero)
    {
        // Edge case: r == 0 � should return 1 (must retry)
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        uint32_t h_result = 99;

        SignStep3Wrapper_CPU(&h_result, h_r);

        EXPECT_EQ(h_result, 1U);  // 1 = r is zero, must retry with new k
    }

    TEST(SignStepTests, Step4_ComputeKInv)
    {
        uint64_t h_k[4] = {
            0x0fedcba987654321ULL,
            0x0fedcba987654321ULL,
            0x0fedcba987654321ULL,
            0x0fedcba987654321ULL
        };
        uint64_t h_k_inv[4] = { 0, 0, 0, 0 };

        SignStep4Wrapper_CPU(h_k_inv, h_k);

        EXPECT_EQ(h_k_inv[0], 0xbd80f10a4f005f6bULL);
        EXPECT_EQ(h_k_inv[1], 0x8b069ba5671782c4ULL);
        EXPECT_EQ(h_k_inv[2], 0x5369c11f08128017ULL);
        EXPECT_EQ(h_k_inv[3], 0x18cea05ae1f817b4ULL);
    }

    TEST(SignStepTests, Step5_ComputeTmp)
    {
        uint64_t h_r[4] = {
            0x98a4d3f423857b62ULL,
            0xc241d0bb727d1c20ULL,
            0xa5e5e2f3b4d7dcb5ULL,
            0xfd1b7de8c449eecdULL
        };
        uint64_t h_privkey[4] = {
            0x9012345678901234ULL,
            0x3456789012345678ULL,
            0x7890123456789012ULL,
            0x1234567890123456ULL
        };
        uint64_t h_tmp[4] = { 0, 0, 0, 0 };

        SignStep5Wrapper_CPU(h_tmp, h_r, h_privkey);

        EXPECT_EQ(h_tmp[0], 0xe3bd2d5705e756fdULL);
        EXPECT_EQ(h_tmp[1], 0x52da72f23f132e18ULL);
        EXPECT_EQ(h_tmp[2], 0x23b1ac26ed3a03a6ULL);
        EXPECT_EQ(h_tmp[3], 0xaf8c44262883a001ULL);
    }

    TEST(SignStepTests, Step6_ComputeInner)
    {
        uint64_t h_message[4] = {
            0xabcdef0123456789ULL,
            0xabcdef0123456789ULL,
            0xabcdef0123456789ULL,
            0xabcdef0123456789ULL
        };
        uint64_t h_tmp[4] = {
            0xe3bd2d5705e756fdULL,
            0x52da72f23f132e18ULL,
            0x23b1ac26ed3a03a6ULL,
            0xaf8c44262883a001ULL
        };
        uint64_t h_inner[4] = { 0, 0, 0, 0 };

        SignStep6Wrapper_CPU(h_inner, h_message, h_tmp);

        // Expected from Python Step 7
        EXPECT_EQ(h_inner[0], 0xcfb8bdcb58f67d45ULL);
        EXPECT_EQ(h_inner[1], 0x43f9850cb30ff566ULL);
        EXPECT_EQ(h_inner[2], 0xcf7f9b28107f6b31ULL);
        EXPECT_EQ(h_inner[3], 0x5b5a33274bc9078aULL);
    }

    TEST(SignStepTests, Step6_NoOverflow)
    {
        // Small values � no overflow
        uint64_t h_message[4] = { 5, 0, 0, 0 };
        uint64_t h_tmp[4] = { 3, 0, 0, 0 };
        uint64_t h_inner[4] = { 0, 0, 0, 0 };

        SignStep6Wrapper_CPU(h_inner, h_message, h_tmp);

        // 5 + 3 = 8, no overflow, no reduction needed
        EXPECT_EQ(h_inner[0], 8ULL);
        EXPECT_EQ(h_inner[1], 0ULL);
        EXPECT_EQ(h_inner[2], 0ULL);
        EXPECT_EQ(h_inner[3], 0ULL);
    }

    TEST(SignStepTests, Step7_ComputeS)
    {
        uint64_t h_k_inv[4] = {
            0xbd80f10a4f005f6bULL,
            0x8b069ba5671782c4ULL,
            0x5369c11f08128017ULL,
            0x18cea05ae1f817b4ULL
        };
        uint64_t h_inner[4] = {
            0xcfb8bdcb58f67d45ULL,
            0x43f9850cb30ff566ULL,
            0xcf7f9b28107f6b31ULL,
            0x5b5a33274bc9078aULL
        };
        uint64_t h_s[4] = { 0, 0, 0, 0 };

        SignStep7Wrapper_CPU(h_s, h_k_inv, h_inner);

        EXPECT_EQ(h_s[0], 0xae7e12faa69ca8a6ULL);
        EXPECT_EQ(h_s[1], 0x0b3e0f9211d2a7e7ULL);
        EXPECT_EQ(h_s[2], 0xaffbe437bdb90b7eULL);
        EXPECT_EQ(h_s[3], 0xf45880469cb72fc7ULL);
    }

} // namespace ParallelNotary