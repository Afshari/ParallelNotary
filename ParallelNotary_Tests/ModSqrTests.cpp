#include "pch.h"
#include "cpu/GPUMath.h"

namespace ParallelNotary {
    TEST(ModSqrTests, SquareOfTwo)
    {
        uint64_t h_up[4] = { 2, 0, 0, 0 };
        uint64_t h_rp[4] = { 0, 0, 0, 0 };

        ModSqrWrapper_CPU(h_rp, h_up);

        EXPECT_EQ(h_rp[0], 0x4ULL);
        EXPECT_EQ(h_rp[1], 0x0ULL);
        EXPECT_EQ(h_rp[2], 0x0ULL);
        EXPECT_EQ(h_rp[3], 0x0ULL);
    }

    TEST(ModSqrTests, SquareOfZero)
    {
        uint64_t h_up[4] = { 0, 0, 0, 0 };
        uint64_t h_rp[4] = { 0, 0, 0, 0 };

        ModSqrWrapper_CPU(h_rp, h_up);

        EXPECT_EQ(h_rp[0], 0x0ULL);
        EXPECT_EQ(h_rp[1], 0x0ULL);
        EXPECT_EQ(h_rp[2], 0x0ULL);
        EXPECT_EQ(h_rp[3], 0x0ULL);
    }

    TEST(ModSqrTests, SquareOfThree)
    {
        uint64_t h_up[4] = { 3, 0, 0, 0 };
        uint64_t h_rp[4] = { 0, 0, 0, 0 };

        ModSqrWrapper_CPU(h_rp, h_up);

        EXPECT_EQ(h_rp[0], 0x9ULL);
        EXPECT_EQ(h_rp[1], 0x0ULL);
        EXPECT_EQ(h_rp[2], 0x0ULL);
        EXPECT_EQ(h_rp[3], 0x0ULL);
    }

    TEST(ModSqrTests, SquareOfPMinusOne)
    {
        uint64_t h_up[4] = {
            0xFFFFFFFEFFFFFC2EULL,
            0xFFFFFFFFFFFFFFFFULL,
            0xFFFFFFFFFFFFFFFFULL,
            0xFFFFFFFFFFFFFFFFULL
        };
        uint64_t h_rp[4] = { 0, 0, 0, 0 };
        ModSqrWrapper_CPU(h_rp, h_up);
        EXPECT_EQ(h_rp[0], 0x0000000000000001ULL);
        EXPECT_EQ(h_rp[1], 0x0000000000000000ULL);
        EXPECT_EQ(h_rp[2], 0x0000000000000000ULL);
        EXPECT_EQ(h_rp[3], 0x0000000000000000ULL);
    }

} // namespace ParallelNotary