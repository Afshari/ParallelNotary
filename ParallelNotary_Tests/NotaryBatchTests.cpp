#include "pch.h"
#include "TestHelpers.h"
#include "Notary.h"
#include "FileTask.h"
#include "FileIO.h"
#include "Keys.h"

namespace ParallelNotary {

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

    class NotaryBatchTests : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            Keys::Load("../../keys.json");
        }
    };

    // Helper 
    // builds a FileTask with data and k filled in
    static FileTask MakeTask(const std::string& filepath, uint64_t* k)
    {
        FileTask task;
        task.filepath = filepath;
        task.data = FileIO::ReadFile(filepath, 1024);
        if (task.data.empty())
            task.status = FileTaskStatus::FileReadError;
        else
            task.status = FileTaskStatus::Pending;

        for (int i = 0; i < 4; i++)
            task.k[i] = k[i];

        return task;
    }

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

    TEST_F(NotaryBatchTests, SignBatch_AllSuccess)
    {
        std::vector<FileTask> tasks;
        for (const auto& path : GetBatchFilePaths())
            tasks.push_back(MakeTask(path, h_k));

        auto result = Notary::SignBatch(tasks);

        ASSERT_EQ(result.size(), 5);
        for (const auto& task : result)
        {
            EXPECT_EQ(task.status, FileTaskStatus::Success);
            EXPECT_NE(task.r[0], 0ULL);
            EXPECT_NE(task.s[0], 0ULL);
        }
    }

    TEST_F(NotaryBatchTests, SignAndVerifyBatch_AllPass)
    {
        std::vector<FileTask> tasks;
        for (const auto& path : GetBatchFilePaths())
            tasks.push_back(MakeTask(path, h_k));

        // Sign
        auto signed_tasks = Notary::SignBatch(tasks);
        ASSERT_EQ(signed_tasks.size(), 5);

        // Verify
        auto verified = Notary::VerifyBatch(signed_tasks);
        ASSERT_EQ(verified.size(), 5);
        for (const auto& task : verified)
        {
            EXPECT_EQ(task.status, FileTaskStatus::Success);
            EXPECT_EQ(task.verify_result, 1U);
        }
    }

    TEST_F(NotaryBatchTests, SignBatch_MissingFile)
    {
        std::vector<FileTask> tasks;
        tasks.push_back(MakeTask(GetTestDataPath("batch/invoice_001.txt"), h_k));
        tasks.push_back(MakeTask(GetTestDataPath("batch/nonexistent.txt"), h_k));
        tasks.push_back(MakeTask(GetTestDataPath("batch/invoice_003.txt"), h_k));

        auto result = Notary::SignBatch(tasks);

        ASSERT_EQ(result.size(), 3);
        EXPECT_EQ(result[0].status, FileTaskStatus::Success);
        EXPECT_EQ(result[1].status, FileTaskStatus::FileReadError);
        EXPECT_EQ(result[2].status, FileTaskStatus::Success);
    }

    TEST_F(NotaryBatchTests, VerifyBatch_TamperedFile)
    {
        std::vector<FileTask> tasks;
        for (const auto& path : GetBatchFilePaths())
            tasks.push_back(MakeTask(path, h_k));

        // Sign all 5 files
        auto signed_tasks = Notary::SignBatch(tasks);
        ASSERT_EQ(signed_tasks.size(), 5);

        // Tamper with task 2 
        // corrupt the data
        signed_tasks[2].data[0] ^= 0xFF;

        // Verify 
        // task 2 should fail
        auto verified = Notary::VerifyBatch(signed_tasks);
        EXPECT_EQ(verified[0].status, FileTaskStatus::Success);
        EXPECT_EQ(verified[1].status, FileTaskStatus::Success);
        EXPECT_EQ(verified[2].status, FileTaskStatus::VerifyError);
        EXPECT_EQ(verified[3].status, FileTaskStatus::Success);
        EXPECT_EQ(verified[4].status, FileTaskStatus::Success);
    }

} // namespace ParallelNotary