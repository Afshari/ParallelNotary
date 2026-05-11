#include "pch.h"
#include "TestHelpers.h"
#include "Notary.h"
#include "FileTask.h"

// Known keys reused from ECDSATests
static uint64_t privkey[4] = {
    0x9012345678901234ULL,
    0x3456789012345678ULL,
    0x7890123456789012ULL,
    0x1234567890123456ULL
};

static uint64_t h_k[4] = {
    0x0fedcba987654321ULL,
    0x0fedcba987654321ULL,
    0x0fedcba987654321ULL,
    0x0fedcba987654321ULL
};

static uint64_t pubkey_x[4] = {
    0xdfc1c8f353a6983eULL,
    0x14ef8415b9de90ceULL,
    0x39c31b70a893ab67ULL,
    0xe90c7d3640a15688ULL
};

static uint64_t pubkey_y[4] = {
    0x3e932dbd42362d34ULL,
    0x567d79bee89830e6ULL,
    0x4bdd65a2003f6619ULL,
    0x625529392df7fa51ULL
};

static std::vector<std::string> GetBatchFilePaths()
{
    return {
        GetTestDataPath("batch/invoice_001.txt"),
        GetTestDataPath("batch/invoice_002.txt"),
        GetTestDataPath("batch/invoice_003.txt"),
        GetTestDataPath("batch/invoice_004.txt"),
        GetTestDataPath("batch/invoice_005.txt")
    };
}

TEST(NotaryBatchTests, SignBatch_AllSuccess)
{
    auto tasks = Notary::SignBatch(GetBatchFilePaths(), privkey, h_k);

    ASSERT_EQ(tasks.size(), 5);
    for (const auto& task : tasks)
    {
        EXPECT_EQ(task.status, FileTaskStatus::Success);
        EXPECT_NE(task.r[0], 0ULL);
        EXPECT_NE(task.s[0], 0ULL);
    }
}

TEST(NotaryBatchTests, SignAndVerifyBatch_AllPass)
{
    // Sign
    auto tasks = Notary::SignBatch(GetBatchFilePaths(), privkey, h_k);
    ASSERT_EQ(tasks.size(), 5);

    // Verify
    auto verified = Notary::VerifyBatch(tasks, pubkey_x, pubkey_y);
    ASSERT_EQ(verified.size(), 5);

    for (const auto& task : verified)
    {
        EXPECT_EQ(task.status, FileTaskStatus::Success);
        EXPECT_EQ(task.verify_result, 1U);
    }
}

TEST(NotaryBatchTests, SignBatch_MissingFile)
{
    std::vector<std::string> filepaths = {
        GetTestDataPath("batch/invoice_001.txt"),
        GetTestDataPath("batch/nonexistent.txt"),  // missing
        GetTestDataPath("batch/invoice_003.txt")
    };

    auto tasks = Notary::SignBatch(filepaths, privkey, h_k);

    ASSERT_EQ(tasks.size(), 3);
    EXPECT_EQ(tasks[0].status, FileTaskStatus::Success);
    EXPECT_EQ(tasks[1].status, FileTaskStatus::FileReadError);
    EXPECT_EQ(tasks[2].status, FileTaskStatus::Success);
}

TEST(NotaryBatchTests, VerifyBatch_TamperedFile)
{
    // Sign all 5 files
    auto tasks = Notary::SignBatch(GetBatchFilePaths(), privkey, h_k);
    ASSERT_EQ(tasks.size(), 5);

    // Tamper with task 2 — change its filepath to a different file
    tasks[2].filepath = GetTestDataPath("batch/invoice_001.txt");

    // Verify — task 2 should fail
    auto verified = Notary::VerifyBatch(tasks, pubkey_x, pubkey_y);

    EXPECT_EQ(verified[0].status, FileTaskStatus::Success);
    EXPECT_EQ(verified[1].status, FileTaskStatus::Success);
    EXPECT_EQ(verified[2].status, FileTaskStatus::VerifyError);
    EXPECT_EQ(verified[3].status, FileTaskStatus::Success);
    EXPECT_EQ(verified[4].status, FileTaskStatus::Success);
}