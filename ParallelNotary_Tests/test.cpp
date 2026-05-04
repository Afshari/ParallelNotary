#include "pch.h"
#include "gpu\GPUMath.h"

TEST(TestCaseName, TestName) {
  EXPECT_EQ(1, 1);
  EXPECT_TRUE(true);
}

TEST(ModMultTests, BasicMultiplication)
{
    uint64_t h_r[4] = { 0 };
    uint64_t h_a[4] = { 1, 0, 0, 0 };
    uint64_t h_b[4] = { 2, 0, 0, 0 };

    ModMultWrapper_CPU(h_r, h_a, h_b);

    EXPECT_EQ(h_r[0], 2ULL);
}