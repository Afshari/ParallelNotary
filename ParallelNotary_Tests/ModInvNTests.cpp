#include "pch.h"
#include "cpu/GPUMath.h"

namespace ParallelNotary {
    TEST(ModInvNTests, InverseOfOne)
    {
        uint64_t h_r[4] = { 1, 0, 0, 0 };
        ModInvNWrapper_CPU(h_r);
        EXPECT_EQ(h_r[0], 0x0000000000000001ULL);
        EXPECT_EQ(h_r[1], 0x0000000000000000ULL);
        EXPECT_EQ(h_r[2], 0x0000000000000000ULL);
        EXPECT_EQ(h_r[3], 0x0000000000000000ULL);
    }

    TEST(ModInvNTests, InverseOfTwo)
    {
        uint64_t h_r[4] = { 2, 0, 0, 0 };
        ModInvNWrapper_CPU(h_r);
        EXPECT_EQ(h_r[0], 0xdfe92f46681b20a1ULL);
        EXPECT_EQ(h_r[1], 0x5d576e7357a4501dULL);
        EXPECT_EQ(h_r[2], 0xffffffffffffffffULL);
        EXPECT_EQ(h_r[3], 0x7fffffffffffffffULL);
    }

    TEST(ModInvNTests, InverseOfNMinusOne)
    {
        // N-1 is self-inverse since (N-1)*(N-1) = 1 mod N
        uint64_t h_r[4] = {
            0xBFD25E8CD0364140ULL,
            0xBAAEDCE6AF48A03BULL,
            0xFFFFFFFFFFFFFFFEULL,
            0xFFFFFFFFFFFFFFFFULL
        };
        ModInvNWrapper_CPU(h_r);
        EXPECT_EQ(h_r[0], 0xbfd25e8cd0364140ULL);
        EXPECT_EQ(h_r[1], 0xbaaedce6af48a03bULL);
        EXPECT_EQ(h_r[2], 0xfffffffffffffffeULL);
        EXPECT_EQ(h_r[3], 0xffffffffffffffffULL);
    }

    TEST(ModInvNTests, InverseOfZero)
    {
        uint64_t h_r[4] = { 0, 0, 0, 0 };
        ModInvNWrapper_CPU(h_r);
        EXPECT_EQ(h_r[0], 0ULL);
        EXPECT_EQ(h_r[1], 0ULL);
        EXPECT_EQ(h_r[2], 0ULL);
        EXPECT_EQ(h_r[3], 0ULL);
    }

} // namespace ParallelNotary