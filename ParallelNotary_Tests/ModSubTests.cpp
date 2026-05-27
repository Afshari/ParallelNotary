#include "pch.h"
#include "cpu/GPUMath.h"

namespace ParallelNotary {

    // ModSub256(r, a, b)
    TEST(ModSubTests, SimpleCaseThreeArg)
    {
        uint64_t h_a[4] = { 5, 0, 0, 0 };
        uint64_t h_b[4] = { 3, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };

        ModSubWrapper_CPU(h_r, h_a, h_b);

        EXPECT_EQ(h_r[0], 0x2ULL);
        EXPECT_EQ(h_r[1], 0x0ULL);
        EXPECT_EQ(h_r[2], 0x0ULL);
        EXPECT_EQ(h_r[3], 0x0ULL);
    }

    TEST(ModSubTests, UnderflowThreeArg)
    {
        uint64_t h_a[4] = { 3, 0, 0, 0 };
        uint64_t h_b[4] = { 5, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };

        ModSubWrapper_CPU(h_r, h_a, h_b);

        EXPECT_EQ(h_r[0], 0xfffffffefffffc2dULL);
        EXPECT_EQ(h_r[1], 0xffffffffffffffffULL);
        EXPECT_EQ(h_r[2], 0xffffffffffffffffULL);
        EXPECT_EQ(h_r[3], 0xffffffffffffffffULL);
    }

    // ModSub256(r, b) in-place
    TEST(ModSubTests, SimpleCaseInPlace)
    {
        uint64_t h_r[4] = { 5, 0, 0, 0 };
        uint64_t h_b[4] = { 3, 0, 0, 0 };

        ModSubInPlaceWrapper_CPU(h_r, h_b);

        EXPECT_EQ(h_r[0], 0x2ULL);
        EXPECT_EQ(h_r[1], 0x0ULL);
        EXPECT_EQ(h_r[2], 0x0ULL);
        EXPECT_EQ(h_r[3], 0x0ULL);
    }

    TEST(ModSubTests, UnderflowInPlace)
    {
        uint64_t h_r[4] = { 3, 0, 0, 0 };
        uint64_t h_b[4] = { 5, 0, 0, 0 };

        ModSubInPlaceWrapper_CPU(h_r, h_b);

        EXPECT_EQ(h_r[0], 0xfffffffefffffc2dULL);
        EXPECT_EQ(h_r[1], 0xffffffffffffffffULL);
        EXPECT_EQ(h_r[2], 0xffffffffffffffffULL);
        EXPECT_EQ(h_r[3], 0xffffffffffffffffULL);
    }

    TEST(ModSubTests, SubtractZero)
    {
        uint64_t h_a[4] = { 5, 0, 0, 0 };
        uint64_t h_b[4] = { 0, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };

        ModSubWrapper_CPU(h_r, h_a, h_b);

        EXPECT_EQ(h_r[0], 0x5ULL);
        EXPECT_EQ(h_r[1], 0x0ULL);
        EXPECT_EQ(h_r[2], 0x0ULL);
        EXPECT_EQ(h_r[3], 0x0ULL);
    }

    TEST(ModSubTests, ZeroMinusA)
    {
        uint64_t h_a[4] = { 0, 0, 0, 0 };
        uint64_t h_b[4] = { 5, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };

        ModSubWrapper_CPU(h_r, h_a, h_b);

        EXPECT_EQ(h_r[0], 0xfffffffefffffc2aULL);
        EXPECT_EQ(h_r[1], 0xffffffffffffffffULL);
        EXPECT_EQ(h_r[2], 0xffffffffffffffffULL);
        EXPECT_EQ(h_r[3], 0xffffffffffffffffULL);
    }

    TEST(ModSubTests, SubtractItself)
    {
        uint64_t h_a[4] = { 5, 0, 0, 0 };
        uint64_t h_b[4] = { 5, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };

        ModSubWrapper_CPU(h_r, h_a, h_b);

        EXPECT_EQ(h_r[0], 0x0ULL);
        EXPECT_EQ(h_r[1], 0x0ULL);
        EXPECT_EQ(h_r[2], 0x0ULL);
        EXPECT_EQ(h_r[3], 0x0ULL);
    }

    TEST(ModSubTests, SubtractPMinusOne)
    {
        uint64_t h_a[4] = { 5, 0, 0, 0 };
        uint64_t h_b[4] = {
            0xFFFFFFFEFFFFFC2EULL,
            0xFFFFFFFFFFFFFFFFULL,
            0xFFFFFFFFFFFFFFFFULL,
            0xFFFFFFFFFFFFFFFFULL
        };
        uint64_t h_r[4] = { 0, 0, 0, 0 };

        ModSubWrapper_CPU(h_r, h_a, h_b);

        EXPECT_EQ(h_r[0], 0x6ULL);
        EXPECT_EQ(h_r[1], 0x0ULL);
        EXPECT_EQ(h_r[2], 0x0ULL);
        EXPECT_EQ(h_r[3], 0x0ULL);
    }

} // namespace ParallelNotary