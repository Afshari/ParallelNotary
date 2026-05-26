#include "pch.h"
#include <filesystem>
#include "HasherSignerThread.h"
#include "KGeneratorThread.h"
#include "SigningReaderThread.h"
#include "ThreadSafeQueue.h"
#include "Notary.h"
#include "Keys.h"
#include "Config.h"
#include "TestHelpers.h"


namespace ParallelNotary {

    namespace fs = std::filesystem;

    static uint64_t h_pubkey_x[4] = {
        0xdfc1c8f353a6983eULL,
        0x14ef8415b9de90ceULL,
        0x39c31b70a893ab67ULL,
        0xe90c7d3640a15688ULL
    };

    static uint64_t h_pubkey_y[4] = {
        0x3e932dbd42362d34ULL,
        0x567d79bee89830e6ULL,
        0x4bdd65a2003f6619ULL,
        0x625529392df7fa51ULL
    };

    class HasherSignerThreadTest : public ::testing::Test
    {
    protected:
        fs::path temp_dir;

        void SetUp() override
        {
            temp_dir = fs::temp_directory_path() / "HasherSignerThreadTests";
            fs::create_directories(temp_dir);

            Config config = Config::Default();
            config.batch_size = 10;
            config.max_file_size = 1024;
            Notary::SetConfig(config);

            Keys::Load("../../keys.json");
        }

        void TearDown() override
        {
            fs::remove_all(temp_dir);
        }
    };

    // Test 1: Single valid file gets signed 
    // r and s are non-zero
    TEST_F(HasherSignerThreadTest, SingleFile_GetsSignedSuccessfully)
    {
        auto path = CreateTempFile(temp_dir, "file1.txt", "hello world");

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        RunPipeline({ path }, input_queue, kgen_queue, output_queue);

        auto batch = output_queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 1);

        const auto& task = batch->at(0);
        EXPECT_EQ(task.status, FileTaskStatus::Success);

        bool r_nonzero = false, s_nonzero = false;
        for (int i = 0; i < 4; i++)
        {
            if (task.r[i] != 0) r_nonzero = true;
            if (task.s[i] != 0) s_nonzero = true;
        }
        EXPECT_TRUE(r_nonzero);
        EXPECT_TRUE(s_nonzero);

        auto next = output_queue.pop();
        EXPECT_FALSE(next.has_value());
    }

    // Test 2: Multiple files 
    // all get signed
    TEST_F(HasherSignerThreadTest, MultipleFiles_AllGetSigned)
    {
        std::vector<std::string> paths;
        for (int i = 0; i < 5; i++)
            paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "content" + std::to_string(i)));

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        RunPipeline(paths, input_queue, kgen_queue, output_queue);

        auto batch = output_queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 5);

        for (const auto& task : *batch)
            EXPECT_EQ(task.status, FileTaskStatus::Success);

        auto next = output_queue.pop();
        EXPECT_FALSE(next.has_value());
    }

    // Test 3: File with FileReadError is passed through 
    // not signed
    TEST_F(HasherSignerThreadTest, FileReadError_PassedThrough_NotSigned)
    {
        std::vector<std::string> paths = { (temp_dir / "doesnotexist.txt").string() };

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        RunPipeline(paths, input_queue, kgen_queue, output_queue);

        auto batch = output_queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 1);
        EXPECT_EQ(batch->at(0).status, FileTaskStatus::FileReadError);

        for (int i = 0; i < 4; i++)
        {
            EXPECT_EQ(batch->at(0).r[i], 0);
            EXPECT_EQ(batch->at(0).s[i], 0);
        }
    }

    // Test 4: Multiple batches 
    // all processed
    TEST_F(HasherSignerThreadTest, MultipleBatches_AllProcessed)
    {
        std::vector<std::string> paths;
        for (int i = 0; i < 7; i++)
            paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "data"));

        Config config = Config::Default();
        config.batch_size = 3;
        config.max_file_size = 1024;
        Notary::SetConfig(config);

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        RunPipeline(paths, input_queue, kgen_queue, output_queue);

        int total = 0;
        while (true)
        {
            auto batch = output_queue.pop();
            if (!batch.has_value()) break;
            total += (int)batch->size();
            for (const auto& task : *batch)
                EXPECT_EQ(task.status, FileTaskStatus::Success);
        }

        EXPECT_EQ(total, 7);
    }

    // Test 5: Signed result is verifiable with public key
    TEST_F(HasherSignerThreadTest, SignedFile_VerifiesCorrectly)
    {
        auto path = CreateTempFile(temp_dir, "verify.txt", "hello world");

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        RunPipeline({ path }, input_queue, kgen_queue, output_queue);

        auto batch = output_queue.pop();
        ASSERT_TRUE(batch.has_value());

        auto& task = batch->at(0);
        EXPECT_EQ(task.status, FileTaskStatus::Success);

        auto results = Notary::VerifyBatch(*batch);
        ASSERT_EQ(results.size(), 1);
        EXPECT_EQ(results[0].verify_result, 1U);
    }

} // namespace ParallelNotary