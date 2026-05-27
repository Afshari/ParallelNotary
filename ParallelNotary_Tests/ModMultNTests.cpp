#include "pch.h"
#include "cpu/GPUMath.h"

namespace ParallelNotary {
    TEST(ModMultNTests, SimpleCaseThreeArg)
    {
        uint64_t h_a[4] = { 2, 0, 0, 0 };
        uint64_t h_b[4] = { 3, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        ModMultNWrapper_CPU(h_r, h_a, h_b);
        EXPECT_EQ(h_r[0], 0x0000000000000006ULL);
        EXPECT_EQ(h_r[1], 0x0000000000000000ULL);
        EXPECT_EQ(h_r[2], 0x0000000000000000ULL);
        EXPECT_EQ(h_r[3], 0x0000000000000000ULL);
    }

    TEST(ModMultNTests, LargeMultiply)
    {
        uint64_t h_a[4] = {
            0x59f2815b16f81798ULL,
            0x029bfcdb2dce28d9ULL,
            0x55a06295ce870b07ULL,
            0x79be667ef9dcbbacULL
        };
        uint64_t h_b[4] = {
            0x9c47d08ffb10d4b8ULL,
            0xfd17b448a6855419ULL,
            0x5da4fbfc0e1108a8ULL,
            0x483ada7726a3c465ULL
        };
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        ModMultNWrapper_CPU(h_r, h_a, h_b);
        EXPECT_EQ(h_r[0], 0x7a4bf5d9ae2d10edULL);
        EXPECT_EQ(h_r[1], 0xfff610a36bdf4684ULL);
        EXPECT_EQ(h_r[2], 0x8910907e85b5b801ULL);
        EXPECT_EQ(h_r[3], 0x805714a252d0c0b5ULL);
    }

    // (n-1)^2 mod n = 1
    TEST(ModMultNTests, NMinusOneSquared)
    {
        uint64_t h_a[4] = {
            0xBFD25E8CD0364140ULL,
            0xBAAEDCE6AF48A03BULL,
            0xFFFFFFFFFFFFFFFEULL,
            0xFFFFFFFFFFFFFFFFULL
        };
        uint64_t h_b[4] = {
            0xBFD25E8CD0364140ULL,
            0xBAAEDCE6AF48A03BULL,
            0xFFFFFFFFFFFFFFFEULL,
            0xFFFFFFFFFFFFFFFFULL
        };
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        ModMultNWrapper_CPU(h_r, h_a, h_b);
        EXPECT_EQ(h_r[0], 0x0000000000000001ULL);
        EXPECT_EQ(h_r[1], 0x0000000000000000ULL);
        EXPECT_EQ(h_r[2], 0x0000000000000000ULL);
        EXPECT_EQ(h_r[3], 0x0000000000000000ULL);
    }

} // namespace ParallelNotary