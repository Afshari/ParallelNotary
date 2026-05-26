#include "pch.h"
#include "cpu/GPUMath.h"


namespace ParallelNotary {
    TEST(PointDoubleTests, DoubleG)
    {
        // Input: G
        uint64_t h_px[4] = {
            0x59f2815b16f81798ULL,
            0x029bfcdb2dce28d9ULL,
            0x55a06295ce870b07ULL,
            0x79be667ef9dcbbacULL
        };
        uint64_t h_py[4] = {
            0x9c47d08ffb10d4b8ULL,
            0xfd17b448a6855419ULL,
            0x5da4fbfc0e1108a8ULL,
            0x483ada7726a3c465ULL
        };

        PointDoubleWrapper_CPU(h_px, h_py);

        // Expected: 2*G
        EXPECT_EQ(h_px[0], 0xabac09b95c709ee5ULL);
        EXPECT_EQ(h_px[1], 0x5c778e4b8cef3ca7ULL);
        EXPECT_EQ(h_px[2], 0x3045406e95c07cd8ULL);
        EXPECT_EQ(h_px[3], 0xc6047f9441ed7d6dULL);

        EXPECT_EQ(h_py[0], 0x236431a950cfe52aULL);
        EXPECT_EQ(h_py[1], 0xf7f632653266d0e1ULL);
        EXPECT_EQ(h_py[2], 0xa3c58419466ceaeeULL);
        EXPECT_EQ(h_py[3], 0x1ae168fea63dc339ULL);
    }

    TEST(PointAddTests, GPlus2G)
    {
        // Input P: G
        uint64_t h_px[4] = {
            0x59f2815b16f81798ULL,
            0x029bfcdb2dce28d9ULL,
            0x55a06295ce870b07ULL,
            0x79be667ef9dcbbacULL
        };
        uint64_t h_py[4] = {
            0x9c47d08ffb10d4b8ULL,
            0xfd17b448a6855419ULL,
            0x5da4fbfc0e1108a8ULL,
            0x483ada7726a3c465ULL
        };

        // Input Q: 2G
        uint64_t h_qx[4] = {
            0xabac09b95c709ee5ULL,
            0x5c778e4b8cef3ca7ULL,
            0x3045406e95c07cd8ULL,
            0xc6047f9441ed7d6dULL
        };
        uint64_t h_qy[4] = {
            0x236431a950cfe52aULL,
            0xf7f632653266d0e1ULL,
            0xa3c58419466ceaeeULL,
            0x1ae168fea63dc339ULL
        };

        PointAddWrapper_CPU(h_px, h_py, h_qx, h_qy);

        // Expected: 3G
        EXPECT_EQ(h_px[0], 0x8601f113bce036f9ULL);
        EXPECT_EQ(h_px[1], 0xb531c845836f99b0ULL);
        EXPECT_EQ(h_px[2], 0x49344f85f89d5229ULL);
        EXPECT_EQ(h_px[3], 0xf9308a019258c310ULL);

        EXPECT_EQ(h_py[0], 0x6cb9fd7584b8e672ULL);
        EXPECT_EQ(h_py[1], 0x6500a99934c2231bULL);
        EXPECT_EQ(h_py[2], 0x0fe337e62a37f356ULL);
        EXPECT_EQ(h_py[3], 0x388f7b0f632de814ULL);
    }

    TEST(ComputePublicKeyTests, PrivateKeyOne)
    {
        // privkey = 1 ? should return G
        uint64_t h_privkey[4] = { 1, 0, 0, 0 };
        uint64_t h_px[4] = { 0, 0, 0, 0 };
        uint64_t h_py[4] = { 0, 0, 0, 0 };

        ComputePublicKeyWrapper_CPU(h_px, h_py, h_privkey);

        EXPECT_EQ(h_px[0], 0x59f2815b16f81798ULL);
        EXPECT_EQ(h_px[1], 0x029bfcdb2dce28d9ULL);
        EXPECT_EQ(h_px[2], 0x55a06295ce870b07ULL);
        EXPECT_EQ(h_px[3], 0x79be667ef9dcbbacULL);

        EXPECT_EQ(h_py[0], 0x9c47d08ffb10d4b8ULL);
        EXPECT_EQ(h_py[1], 0xfd17b448a6855419ULL);
        EXPECT_EQ(h_py[2], 0x5da4fbfc0e1108a8ULL);
        EXPECT_EQ(h_py[3], 0x483ada7726a3c465ULL);
    }

    TEST(ComputePublicKeyTests, PrivateKeyTwo)
    {
        // privkey = 2 ? should return 2G
        uint64_t h_privkey[4] = { 2, 0, 0, 0 };
        uint64_t h_px[4] = { 0, 0, 0, 0 };
        uint64_t h_py[4] = { 0, 0, 0, 0 };

        ComputePublicKeyWrapper_CPU(h_px, h_py, h_privkey);

        EXPECT_EQ(h_px[0], 0xabac09b95c709ee5ULL);
        EXPECT_EQ(h_px[1], 0x5c778e4b8cef3ca7ULL);
        EXPECT_EQ(h_px[2], 0x3045406e95c07cd8ULL);
        EXPECT_EQ(h_px[3], 0xc6047f9441ed7d6dULL);

        EXPECT_EQ(h_py[0], 0x236431a950cfe52aULL);
        EXPECT_EQ(h_py[1], 0xf7f632653266d0e1ULL);
        EXPECT_EQ(h_py[2], 0xa3c58419466ceaeeULL);
        EXPECT_EQ(h_py[3], 0x1ae168fea63dc339ULL);
    }

    TEST(ComputePublicKeyTests, PrivateKeyThree)
    {
        uint64_t h_privkey[4] = { 3, 0, 0, 0 };
        uint64_t h_px[4] = { 0, 0, 0, 0 };
        uint64_t h_py[4] = { 0, 0, 0, 0 };

        ComputePublicKeyWrapper_CPU(h_px, h_py, h_privkey);

        EXPECT_EQ(h_px[0], 0x8601f113bce036f9ULL);
        EXPECT_EQ(h_px[1], 0xb531c845836f99b0ULL);
        EXPECT_EQ(h_px[2], 0x49344f85f89d5229ULL);
        EXPECT_EQ(h_px[3], 0xf9308a019258c310ULL);  // fixed!

        EXPECT_EQ(h_py[0], 0x6cb9fd7584b8e672ULL);
        EXPECT_EQ(h_py[1], 0x6500a99934c2231bULL);
        EXPECT_EQ(h_py[2], 0x0fe337e62a37f356ULL);
        EXPECT_EQ(h_py[3], 0x388f7b0f632de814ULL);
    }

    TEST(ComputePublicKeyTests, PrivateKeyLarge)
    {
        uint64_t h_privkey[4] = { 123456789012345ULL, 0, 0, 0 };
        uint64_t h_px[4] = { 0, 0, 0, 0 };
        uint64_t h_py[4] = { 0, 0, 0, 0 };

        ComputePublicKeyWrapper_CPU(h_px, h_py, h_privkey);

        EXPECT_EQ(h_px[0], 0x518e2589aea73ea6ULL);
        EXPECT_EQ(h_px[1], 0xf412c331367c5dfcULL);
        EXPECT_EQ(h_px[2], 0x67902f426d4cb1dfULL);
        EXPECT_EQ(h_px[3], 0x17d5f5cdc934b738ULL);

        EXPECT_EQ(h_py[0], 0x2426fa5d8781f00dULL);
        EXPECT_EQ(h_py[1], 0x3f50f3175b96386bULL);
        EXPECT_EQ(h_py[2], 0x3c7382f4517ba527ULL);
        EXPECT_EQ(h_py[3], 0xa6762687ea9aebfeULL);
    }

} // namespace ParallelNotary