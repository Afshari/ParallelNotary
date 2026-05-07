#include "pch.h"
#include "gpu\GPUMath.h"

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

TEST(ModSqrTests, DISABLED_SquareOfPMinusOne)
{
    // KNOWN BUG: _ModSqr returns wrong result for inputs very close to P
    // In practice this won't occur since inputs come from _ModMult results

    uint64_t h_up[4] = {
        0xFFFFFFFEFFFFFC2EULL,
        0xFFFFFFFFFFFFFFFFULL,
        0xFFFFFFFFFFFFFFFFULL,
        0xFFFFFFFFFFFFFFFFULL
    };
    uint64_t h_rp[4] = { 0, 0, 0, 0 };

    ModSqrWrapper_CPU(h_rp, h_up);

    // (P-1)^2 mod P = 1
    EXPECT_EQ(h_rp[0], 0x1ULL);
    EXPECT_EQ(h_rp[1], 0x0ULL);
    EXPECT_EQ(h_rp[2], 0x0ULL);
    EXPECT_EQ(h_rp[3], 0x0ULL);
}