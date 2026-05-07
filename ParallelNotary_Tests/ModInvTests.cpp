#include "pch.h"
#include "gpu\GPUMath.h"


// Test 1: Inverse of 1 should return 1
TEST(ModInvTests, InverseOfOne)
{
    uint64_t h_r[5] = { 1, 0, 0, 0, 0 };

    ModInvWrapper_CPU(h_r);

    EXPECT_EQ(h_r[0], 1ULL);
    EXPECT_EQ(h_r[1], 0ULL);
    EXPECT_EQ(h_r[2], 0ULL);
    EXPECT_EQ(h_r[3], 0ULL);
    EXPECT_EQ(h_r[4], 0ULL);
}

// Test 2: Inverse of 2 (already verified)
TEST(ModInvTests, InverseOfTwo)
{
    uint64_t h_r[5] = { 2, 0, 0, 0, 0 };

    ModInvWrapper_CPU(h_r);

    EXPECT_EQ(h_r[0], 0xffffffff7ffffe18ULL);
    EXPECT_EQ(h_r[1], 0xffffffffffffffffULL);
    EXPECT_EQ(h_r[2], 0xffffffffffffffffULL);
    EXPECT_EQ(h_r[3], 0x7fffffffffffffffULL);
    EXPECT_EQ(h_r[4], 0ULL);
}

// Test 3: Inverse of P-1
// P-1 is its own inverse since (P-1)*(P-1) = P^2 - 2P + 1 == 1 mod P
TEST(ModInvTests, InverseOfPMinusOne)
{
    // P-1 in little-endian limbs
    uint64_t h_r[5] = {
        0xFFFFFFFEFFFFFC2EULL,
        0xFFFFFFFFFFFFFFFFULL,
        0xFFFFFFFFFFFFFFFFULL,
        0xFFFFFFFFFFFFFFFFULL,
        0ULL
    };

    ModInvWrapper_CPU(h_r);

    // Expected: same as input, P-1 is self-inverse
    EXPECT_EQ(h_r[0], 0xFFFFFFFEFFFFFC2EULL);
    EXPECT_EQ(h_r[1], 0xFFFFFFFFFFFFFFFFULL);
    EXPECT_EQ(h_r[2], 0xFFFFFFFFFFFFFFFFULL);
    EXPECT_EQ(h_r[3], 0xFFFFFFFFFFFFFFFFULL);
    EXPECT_EQ(h_r[4], 0ULL);
}

// Test 4: Inverse of 0 should return 0 (no inverse exists)
TEST(ModInvTests, InverseOfZero)
{
    uint64_t h_r[5] = { 0, 0, 0, 0, 0 };

    ModInvWrapper_CPU(h_r);

    EXPECT_EQ(h_r[0], 0ULL);
    EXPECT_EQ(h_r[1], 0ULL);
    EXPECT_EQ(h_r[2], 0ULL);
    EXPECT_EQ(h_r[3], 0ULL);
    EXPECT_EQ(h_r[4], 0ULL);
}
