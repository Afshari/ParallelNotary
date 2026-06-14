#include "pch.h"
#include "cpu/GPUMath.h"

namespace ParallelNotary {
    TEST(ModNegTests, NegOfFiveThreeArg)
    {
        uint64_t h_a[4] = { 5, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };

        ModNegWrapper_CPU(h_r, h_a);

        EXPECT_EQ(h_r[0], 0xfffffffefffffc2aULL);
        EXPECT_EQ(h_r[1], 0xffffffffffffffffULL);
        EXPECT_EQ(h_r[2], 0xffffffffffffffffULL);
        EXPECT_EQ(h_r[3], 0xffffffffffffffffULL);
    }

    TEST(ModNegTests, NegOfZeroTwoArg)
    {
        uint64_t h_a[4] = { 0, 0, 0, 0 };
        uint64_t h_r[4] = { 0, 0, 0, 0 };

        ModNegWrapper_CPU(h_r, h_a);

        // ModNeg256(0) returns P, not 0
        EXPECT_EQ(h_r[0], 0xFFFFFFFEFFFFFC2FULL);
        EXPECT_EQ(h_r[1], 0xFFFFFFFFFFFFFFFFULL);
        EXPECT_EQ(h_r[2], 0xFFFFFFFFFFFFFFFFULL);
        EXPECT_EQ(h_r[3], 0xFFFFFFFFFFFFFFFFULL);
    }

    TEST(ModNegTests, NegOfPMinusOneTwoArg)
    {
        uint64_t h_a[4] = {
            0xFFFFFFFEFFFFFC2EULL,
            0xFFFFFFFFFFFFFFFFULL,
            0xFFFFFFFFFFFFFFFFULL,
            0xFFFFFFFFFFFFFFFFULL
        };
        uint64_t h_r[4] = { 0, 0, 0, 0 };

        ModNegWrapper_CPU(h_r, h_a);

        EXPECT_EQ(h_r[0], 0x1ULL);
        EXPECT_EQ(h_r[1], 0x0ULL);
        EXPECT_EQ(h_r[2], 0x0ULL);
        EXPECT_EQ(h_r[3], 0x0ULL);
    }

    // ModNeg256(r) in-place

    TEST(ModNegTests, NegOfFiveInPlace)
    {
        uint64_t h_r[4] = { 5, 0, 0, 0 };

        ModNegInPlaceWrapper_CPU(h_r);

        EXPECT_EQ(h_r[0], 0xfffffffefffffc2aULL);
        EXPECT_EQ(h_r[1], 0xffffffffffffffffULL);
        EXPECT_EQ(h_r[2], 0xffffffffffffffffULL);
        EXPECT_EQ(h_r[3], 0xffffffffffffffffULL);
    }

    TEST(ModNegTests, NegOfZeroInPlace)
    {
        uint64_t h_r[4] = { 0, 0, 0, 0 };

        ModNegInPlaceWrapper_CPU(h_r);

        // Same behaviour - returns P
        EXPECT_EQ(h_r[0], 0xFFFFFFFEFFFFFC2FULL);
        EXPECT_EQ(h_r[1], 0xFFFFFFFFFFFFFFFFULL);
        EXPECT_EQ(h_r[2], 0xFFFFFFFFFFFFFFFFULL);
        EXPECT_EQ(h_r[3], 0xFFFFFFFFFFFFFFFFULL);
    }

    TEST(ModNegTests, NegOfPMinusOneInPlace)
    {
        uint64_t h_r[4] = {
            0xFFFFFFFEFFFFFC2EULL,
            0xFFFFFFFFFFFFFFFFULL,
            0xFFFFFFFFFFFFFFFFULL,
            0xFFFFFFFFFFFFFFFFULL
        };

        ModNegInPlaceWrapper_CPU(h_r);

        EXPECT_EQ(h_r[0], 0x1ULL);
        EXPECT_EQ(h_r[1], 0x0ULL);
        EXPECT_EQ(h_r[2], 0x0ULL);
        EXPECT_EQ(h_r[3], 0x0ULL);
    }

} // namespace ParallelNotary