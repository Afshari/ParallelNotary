#include "pch.h"
#include <filesystem>
#include "HasherVerifierThread.h"
#include "VerifyReaderThread.h"
#include "ThreadSafeQueue.h"
#include "Notary.h"
#include "Keys.h"
#include "Config.h"
#include "TestHelpers.h"
#include <fstream>
#include <cstring>

namespace ParallelNotary {

    namespace fs = std::filesystem;

    class HasherVerifierThreadTest : public ::testing::Test
    {
    protected:
        fs::path temp_dir;

        void SetUp() override
        {
            temp_dir = fs::temp_directory_path() / "HasherVerifierThreadTests";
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

        // Helper: sign a file and return the resulting FileTask
        FileTask CreateSignedTask(const std::string& filepath, const std::string& content)
        {
            auto path = CreateTempFile(temp_dir, filepath, content);

            ThreadSafeQueue<std::vector<FileTask>> input_queue;
            ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
            ThreadSafeQueue<std::vector<FileTask>> output_queue;

            RunPipeline({ path }, input_queue, kgen_queue, output_queue);

            auto batch = output_queue.pop();
            return batch->at(0);
        }
    };

    // Test 1: Single valid signed task 
    // verify_result is 1 (pass)
    TEST_F(HasherVerifierThreadTest, SingleValidTask_VerifiesSuccessfully)
    {
        auto task = CreateSignedTask("file1.txt", "hello world");
        ASSERT_EQ(task.status, FileTaskStatus::Success);

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        input_queue.push({ task });
        input_queue.close();

        HasherVerifierThread verifier(input_queue, output_queue);
        verifier.run();

        auto batch = output_queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 1);
        EXPECT_EQ(batch->at(0).verify_result, 1U);

        auto next = output_queue.pop();
        EXPECT_FALSE(next.has_value());
    }

    // Test 2: Multiple valid signed tasks 
    // all pass verification
    TEST_F(HasherVerifierThreadTest, MultipleValidTasks_AllVerify)
    {
        std::vector<FileTask> tasks;
        for (int i = 0; i < 5; i++)
            tasks.push_back(CreateSignedTask("f" + std::to_string(i) + ".txt", "content" + std::to_string(i)));

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        input_queue.push(tasks);
        input_queue.close();

        HasherVerifierThread verifier(input_queue, output_queue);
        verifier.run();

        auto batch = output_queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 5);

        for (const auto& task : *batch)
            EXPECT_EQ(task.verify_result, 1U);

        auto next = output_queue.pop();
        EXPECT_FALSE(next.has_value());
    }

    // Test 3: Task with FileReadError is passed through 
    // not verified
    TEST_F(HasherVerifierThreadTest, FileReadError_PassedThrough_NotVerified)
    {
        FileTask bad_task;
        bad_task.filepath = "ghost.signed";
        bad_task.status = FileTaskStatus::FileReadError;

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        input_queue.push({ bad_task });
        input_queue.close();

        HasherVerifierThread verifier(input_queue, output_queue);
        verifier.run();

        auto batch = output_queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 1);
        EXPECT_EQ(batch->at(0).status, FileTaskStatus::FileReadError);

        auto next = output_queue.pop();
        EXPECT_FALSE(next.has_value());
    }

    // Test 4: Task with tampered r 
    // verify_result should be 0 (fail)
    TEST_F(HasherVerifierThreadTest, TamperedR_FailsVerification)
    {
        auto task = CreateSignedTask("tampered.txt", "hello world");
        ASSERT_EQ(task.status, FileTaskStatus::Success);

        // Corrupt r
        task.r[0] ^= 0xDEADBEEFDEADBEEFULL;

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        input_queue.push({ task });
        input_queue.close();

        HasherVerifierThread verifier(input_queue, output_queue);
        verifier.run();

        auto batch = output_queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 1);
        EXPECT_NE(batch->at(0).verify_result, 1U);
    }

    // Test 5: Task with tampered data 
    // verify_result should be 0 (fail)
    TEST_F(HasherVerifierThreadTest, TamperedData_FailsVerification)
    {
        auto task = CreateSignedTask("tampered_data.txt", "hello world");
        ASSERT_EQ(task.status, FileTaskStatus::Success);

        // Corrupt the data
        task.data[0] ^= 0xFF;

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        input_queue.push({ task });
        input_queue.close();

        HasherVerifierThread verifier(input_queue, output_queue);
        verifier.run();

        auto batch = output_queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 1);
        EXPECT_NE(batch->at(0).verify_result, 1U);
    }

    // Test 6: Multiple batches 
    // all processed
    TEST_F(HasherVerifierThreadTest, MultipleBatches_AllProcessed)
    {
        Config config = Config::Default();
        config.batch_size = 3;
        config.max_file_size = 1024;
        Notary::SetConfig(config);

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        for (int b = 0; b < 3; b++)
        {
            std::vector<FileTask> batch;
            for (int i = 0; i < 3; i++)
                batch.push_back(CreateSignedTask("f" + std::to_string(b * 3 + i) + ".txt", "data"));
            input_queue.push(std::move(batch));
        }
        input_queue.close();

        HasherVerifierThread verifier(input_queue, output_queue);
        verifier.run();

        int total = 0;
        while (true)
        {
            auto batch = output_queue.pop();
            if (!batch.has_value()) break;
            total += (int)batch->size();
            for (const auto& task : *batch)
                EXPECT_EQ(task.verify_result, 1U);
        }

        EXPECT_EQ(total, 9);
    }

    // Test 7: Empty queue 
    // output queue closes immediately
    TEST_F(HasherVerifierThreadTest, EmptyQueue_ClosesImmediately)
    {
        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        input_queue.close();

        HasherVerifierThread verifier(input_queue, output_queue);
        verifier.run();

        auto batch = output_queue.pop();
        EXPECT_FALSE(batch.has_value());
    }

} // namespace ParallelNotary