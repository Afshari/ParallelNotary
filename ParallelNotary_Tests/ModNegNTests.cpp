#include "pch.h"
#include "gpu\GPUMath.h"

TEST(ModNegNTests, NegOfFiveTwoArg)
{
    uint64_t h_a[4] = { 5, 0, 0, 0 };
    uint64_t h_r[4] = { 0, 0, 0, 0 };
    ModNegNWrapper_CPU(h_r, h_a);
    EXPECT_EQ(h_r[0], 0xbfd25e8cd036413cULL);
    EXPECT_EQ(h_r[1], 0xbaaedce6af48a03bULL);
    EXPECT_EQ(h_r[2], 0xfffffffffffffffeULL);
    EXPECT_EQ(h_r[3], 0xffffffffffffffffULL);
}

TEST(ModNegNTests, NegOfZeroTwoArg)
{
    uint64_t h_a[4] = { 0, 0, 0, 0 };
    uint64_t h_r[4] = { 0, 0, 0, 0 };
    ModNegNWrapper_CPU(h_r, h_a);
    // same behaviour as ModNeg256 — returns n for input 0
    EXPECT_EQ(h_r[0], 0xBFD25E8CD0364141ULL);
    EXPECT_EQ(h_r[1], 0xBAAEDCE6AF48A03BULL);
    EXPECT_EQ(h_r[2], 0xFFFFFFFFFFFFFFFEULL);
    EXPECT_EQ(h_r[3], 0xFFFFFFFFFFFFFFFFULL);
}

TEST(ModNegNTests, NegOfNMinusOneTwoArg)
{
    uint64_t h_a[4] = {
        0xBFD25E8CD0364140ULL,
        0xBAAEDCE6AF48A03BULL,
        0xFFFFFFFFFFFFFFFEULL,
        0xFFFFFFFFFFFFFFFFULL
    };
    uint64_t h_r[4] = { 0, 0, 0, 0 };
    ModNegNWrapper_CPU(h_r, h_a);
    EXPECT_EQ(h_r[0], 0x1ULL);
    EXPECT_EQ(h_r[1], 0x0ULL);
    EXPECT_EQ(h_r[2], 0x0ULL);
    EXPECT_EQ(h_r[3], 0x0ULL);
}

TEST(ModNegNTests, NegOfFiveInPlace)
{
    uint64_t h_r[4] = { 5, 0, 0, 0 };
    ModNegNInPlaceWrapper_CPU(h_r);
    EXPECT_EQ(h_r[0], 0xbfd25e8cd036413cULL);
    EXPECT_EQ(h_r[1], 0xbaaedce6af48a03bULL);
    EXPECT_EQ(h_r[2], 0xfffffffffffffffeULL);
    EXPECT_EQ(h_r[3], 0xffffffffffffffffULL);
}

TEST(ModNegNTests, NegOfZeroInPlace)
{
    uint64_t h_r[4] = { 0, 0, 0, 0 };
    ModNegNInPlaceWrapper_CPU(h_r);
    // returns n for input 0
    EXPECT_EQ(h_r[0], 0xBFD25E8CD0364141ULL);
    EXPECT_EQ(h_r[1], 0xBAAEDCE6AF48A03BULL);
    EXPECT_EQ(h_r[2], 0xFFFFFFFFFFFFFFFEULL);
    EXPECT_EQ(h_r[3], 0xFFFFFFFFFFFFFFFFULL);
}

TEST(ModNegNTests, NegOfNMinusOneInPlace)
{
    uint64_t h_r[4] = {
        0xBFD25E8CD0364140ULL,
        0xBAAEDCE6AF48A03BULL,
        0xFFFFFFFFFFFFFFFEULL,
        0xFFFFFFFFFFFFFFFFULL
    };
    ModNegNInPlaceWrapper_CPU(h_r);
    EXPECT_EQ(h_r[0], 0x1ULL);
    EXPECT_EQ(h_r[1], 0x0ULL);
    EXPECT_EQ(h_r[2], 0x0ULL);
    EXPECT_EQ(h_r[3], 0x0ULL);
}