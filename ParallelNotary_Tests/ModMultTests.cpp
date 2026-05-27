#include "pch.h"
#include "cpu/GPUMath.h"

namespace ParallelNotary {

    TEST(ModMultTests, SimpleCase)
    {
        uint64_t h_a[4] = { 2, 0, 0, 0 };
        uint64_t h_b[4] = { 3, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        ModMultWrapper_CPU(h_r, h_a, h_b);
        EXPECT_EQ(h_r[0], 0x0000000000000006ULL);
        EXPECT_EQ(h_r[1], 0x0000000000000000ULL);
        EXPECT_EQ(h_r[2], 0x0000000000000000ULL);
        EXPECT_EQ(h_r[3], 0x0000000000000000ULL);
    }

    TEST(ModMultTests, LargeMultiply)
    {
        // Gx * Gy mod P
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
        ModMultWrapper_CPU(h_r, h_a, h_b);
        EXPECT_EQ(h_r[0], 0x56d7e1ce0179fd9bULL);
        EXPECT_EQ(h_r[1], 0x72324aa9dfd3428aULL);
        EXPECT_EQ(h_r[2], 0x9d166034cf3c1a5aULL);
        EXPECT_EQ(h_r[3], 0xfd3dc529c6eb60fbULL);
    }

    TEST(ModMultTests, PMinusOneSquared)
    {
        // (P-1)^2 mod P = 1
        uint64_t h_a[4] = {
            0xFFFFFFFEFFFFFC2EULL,
            0xFFFFFFFFFFFFFFFFULL,
            0xFFFFFFFFFFFFFFFFULL,
            0xFFFFFFFFFFFFFFFFULL
        };
        uint64_t h_b[4] = {
            0xFFFFFFFEFFFFFC2EULL,
            0xFFFFFFFFFFFFFFFFULL,
            0xFFFFFFFFFFFFFFFFULL,
            0xFFFFFFFFFFFFFFFFULL
        };
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        ModMultWrapper_CPU(h_r, h_a, h_b);
        EXPECT_EQ(h_r[0], 0x0000000000000001ULL);
        EXPECT_EQ(h_r[1], 0x0000000000000000ULL);
        EXPECT_EQ(h_r[2], 0x0000000000000000ULL);
        EXPECT_EQ(h_r[3], 0x0000000000000000ULL);
    }

    TEST(ModMultTests, InPlace)
    {
        // r = 2, a = 3 -> r = 6
        uint64_t h_r[4] = { 2, 0, 0, 0 };
        uint64_t h_a[4] = { 3, 0, 0, 0 };
        ModMultInPlaceWrapper_CPU(h_r, h_a);
        EXPECT_EQ(h_r[0], 0x0000000000000006ULL);
        EXPECT_EQ(h_r[1], 0x0000000000000000ULL);
        EXPECT_EQ(h_r[2], 0x0000000000000000ULL);
        EXPECT_EQ(h_r[3], 0x0000000000000000ULL);
    }

} // namespace ParallelNotary