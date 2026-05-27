#include "pch.h"
#include <gtest/gtest.h>
#include "cpu/CGBNCheck.h"

namespace ParallelNotary {
    TEST(CGBN_Add256, SimpleCase)
    {
        // a = 5, b = 3, expected r = 8
        // cgbn_mem_t<256> is 32 bytes = 4 x uint64_t, little-endian limbs
        uint64_t h_a[4] = { 5, 0, 0, 0 };
        uint64_t h_b[4] = { 3, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };

        CGBN_Add256_CPU(h_r, h_a, h_b);

        EXPECT_EQ(h_r[0], 8ULL);
        EXPECT_EQ(h_r[1], 0ULL);
        EXPECT_EQ(h_r[2], 0ULL);
        EXPECT_EQ(h_r[3], 0ULL);
    }

    TEST(CGBN_Add256, CarryIntoLimb1)
    {
        // a = 2^64 - 1, b = 1, expected r[0]=0, r[1]=1
        uint64_t h_a[4] = { 0xFFFFFFFFFFFFFFFFULL, 0, 0, 0 };
        uint64_t h_b[4] = { 1, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };

        CGBN_Add256_CPU(h_r, h_a, h_b);

        EXPECT_EQ(h_r[0], 0ULL);
        EXPECT_EQ(h_r[1], 1ULL);
        EXPECT_EQ(h_r[2], 0ULL);
        EXPECT_EQ(h_r[3], 0ULL);
    }

} // namespace ParallelNotary