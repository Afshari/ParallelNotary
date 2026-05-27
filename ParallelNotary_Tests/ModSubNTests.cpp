#include "pch.h"
#include "cpu/GPUMath.h"

namespace ParallelNotary {
    TEST(ModSubNTests, SimpleCaseThreeArg)
    {
        uint64_t h_a[4] = { 5, 0, 0, 0 };
        uint64_t h_b[4] = { 3, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        ModSubNWrapper_CPU(h_r, h_a, h_b);
        EXPECT_EQ(h_r[0], 0x2ULL);
        EXPECT_EQ(h_r[1], 0x0ULL);
        EXPECT_EQ(h_r[2], 0x0ULL);
        EXPECT_EQ(h_r[3], 0x0ULL);
    }

    TEST(ModSubNTests, UnderflowThreeArg)
    {
        uint64_t h_a[4] = { 3, 0, 0, 0 };
        uint64_t h_b[4] = { 5, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        ModSubNWrapper_CPU(h_r, h_a, h_b);
        EXPECT_EQ(h_r[0], 0xbfd25e8cd036413fULL);
        EXPECT_EQ(h_r[1], 0xbaaedce6af48a03bULL);
        EXPECT_EQ(h_r[2], 0xfffffffffffffffeULL);
        EXPECT_EQ(h_r[3], 0xffffffffffffffffULL);
    }

    TEST(ModSubNTests, ZeroMinusA)
    {
        uint64_t h_a[4] = { 0, 0, 0, 0 };
        uint64_t h_b[4] = { 5, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        ModSubNWrapper_CPU(h_r, h_a, h_b);
        EXPECT_EQ(h_r[0], 0xbfd25e8cd036413cULL);
        EXPECT_EQ(h_r[1], 0xbaaedce6af48a03bULL);
        EXPECT_EQ(h_r[2], 0xfffffffffffffffeULL);
        EXPECT_EQ(h_r[3], 0xffffffffffffffffULL);
    }

    TEST(ModSubNTests, SubtractItself)
    {
        uint64_t h_a[4] = { 5, 0, 0, 0 };
        uint64_t h_b[4] = { 5, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        ModSubNWrapper_CPU(h_r, h_a, h_b);
        EXPECT_EQ(h_r[0], 0x0ULL);
        EXPECT_EQ(h_r[1], 0x0ULL);
        EXPECT_EQ(h_r[2], 0x0ULL);
        EXPECT_EQ(h_r[3], 0x0ULL);
    }

    TEST(ModSubNTests, SubtractNMinusOne)
    {
        uint64_t h_a[4] = { 5, 0, 0, 0 };
        uint64_t h_b[4] = {
            0xBFD25E8CD0364140ULL,
            0xBAAEDCE6AF48A03BULL,
            0xFFFFFFFFFFFFFFFEULL,
            0xFFFFFFFFFFFFFFFFULL
        };
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        ModSubNWrapper_CPU(h_r, h_a, h_b);
        EXPECT_EQ(h_r[0], 0x6ULL);
        EXPECT_EQ(h_r[1], 0x0ULL);
        EXPECT_EQ(h_r[2], 0x0ULL);
        EXPECT_EQ(h_r[3], 0x0ULL);
    }

    // In-place tests
    TEST(ModSubNTests, SimpleCaseInPlace)
    {
        uint64_t h_r[4] = { 5, 0, 0, 0 };
        uint64_t h_b[4] = { 3, 0, 0, 0 };
        ModSubNInPlaceWrapper_CPU(h_r, h_b);
        EXPECT_EQ(h_r[0], 0x2ULL);
        EXPECT_EQ(h_r[1], 0x0ULL);
        EXPECT_EQ(h_r[2], 0x0ULL);
        EXPECT_EQ(h_r[3], 0x0ULL);
    }

    TEST(ModSubNTests, UnderflowInPlace)
    {
        uint64_t h_r[4] = { 3, 0, 0, 0 };
        uint64_t h_b[4] = { 5, 0, 0, 0 };
        ModSubNInPlaceWrapper_CPU(h_r, h_b);
        EXPECT_EQ(h_r[0], 0xbfd25e8cd036413fULL);
        EXPECT_EQ(h_r[1], 0xbaaedce6af48a03bULL);
        EXPECT_EQ(h_r[2], 0xfffffffffffffffeULL);
        EXPECT_EQ(h_r[3], 0xffffffffffffffffULL);
    }

} // namespace ParallelNotary