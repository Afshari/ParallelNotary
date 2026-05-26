#include "pch.h"
#include <filesystem>
#include <array>
#include "KGeneratorThread.h"
#include "SigningReaderThread.h"
#include "ThreadSafeQueue.h"
#include "Notary.h"
#include "Config.h"
#include "TestHelpers.h"


namespace ParallelNotary {
    namespace fs = std::filesystem;

    class KGeneratorThreadTest : public ::testing::Test
    {
    protected:
        fs::path temp_dir;

        void SetUp() override
        {
            temp_dir = fs::temp_directory_path() / "KGeneratorThreadTests";
            fs::create_directories(temp_dir);

            Config config = Config::Default();
            config.batch_size = 10;
            config.max_file_size = 1024;
            Notary::SetConfig(config);
        }

        void TearDown() override
        {
            fs::remove_all(temp_dir);
        }
    };

    // Test 1: Single file 
    // k is non-zero after generation
    TEST_F(KGeneratorThreadTest, SingleFile_KIsNonZero)
    {
        auto path = CreateTempFile(temp_dir, "file1.txt", "hello");

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        SigningReaderThread reader({ path }, input_queue);
        reader.run();

        KGeneratorThread kgen(input_queue, output_queue);
        kgen.run();

        auto batch = output_queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 1);

        const auto& task = batch->at(0);
        EXPECT_EQ(task.status, FileTaskStatus::Pending);

        // k should be non-zero
        bool k_nonzero = false;
        for (int i = 0; i < 4; i++)
            if (task.k[i] != 0) k_nonzero = true;
        EXPECT_TRUE(k_nonzero);

        auto next = output_queue.pop();
        EXPECT_FALSE(next.has_value());
    }

    // Test 2: Multiple files 
    // all get unique k values
    TEST_F(KGeneratorThreadTest, MultipleFiles_AllGetUniqueK)
    {
        std::vector<std::string> paths;
        for (int i = 0; i < 5; i++)
            paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "content"));

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        SigningReaderThread reader(paths, input_queue);
        reader.run();

        KGeneratorThread kgen(input_queue, output_queue);
        kgen.run();

        auto batch = output_queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 5);

        // Collect all k values and check they are unique
        std::vector<std::array<uint64_t, 4>> k_values;
        for (const auto& task : *batch)
        {
            std::array<uint64_t, 4> k = { task.k[0], task.k[1], task.k[2], task.k[3] };
            // Make sure this k hasn't appeared before
            EXPECT_EQ(std::find(k_values.begin(), k_values.end(), k), k_values.end());
            k_values.push_back(k);
        }
    }

    // Test 3: File with FileReadError 
    // k stays zero
    TEST_F(KGeneratorThreadTest, FileReadError_KStaysZero)
    {
        std::vector<std::string> paths = { (temp_dir / "doesnotexist.txt").string() };

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        SigningReaderThread reader(paths, input_queue);
        reader.run();

        KGeneratorThread kgen(input_queue, output_queue);
        kgen.run();

        auto batch = output_queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 1);
        EXPECT_EQ(batch->at(0).status, FileTaskStatus::FileReadError);

        // k should still be zero
        for (int i = 0; i < 4; i++)
            EXPECT_EQ(batch->at(0).k[i], 0);
    }

    // Test 4: Multiple batches 
    // all processed, all get k values
    TEST_F(KGeneratorThreadTest, MultipleBatches_AllGetK)
    {
        std::vector<std::string> paths;
        for (int i = 0; i < 7; i++)
            paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "data"));

        Config config = Config::Default();
        config.batch_size = 3;
        config.max_file_size = 1024;
        Notary::SetConfig(config);

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> output_queue;

        SigningReaderThread reader(paths, input_queue);
        reader.run();

        KGeneratorThread kgen(input_queue, output_queue);
        kgen.run();

        int total = 0;
        while (true)
        {
            auto batch = output_queue.pop();
            if (!batch.has_value()) break;
            total += (int)batch->size();

            for (const auto& task : *batch)
            {
                bool k_nonzero = false;
                for (int i = 0; i < 4; i++)
                    if (task.k[i] != 0) k_nonzero = true;
                EXPECT_TRUE(k_nonzero);
            }
        }

        EXPECT_EQ(total, 7);
    }

    // Test 5: Two runs produce different k values
    TEST_F(KGeneratorThreadTest, TwoRuns_ProduceDifferentK)
    {
        auto path = CreateTempFile(temp_dir, "file1.txt", "hello");

        // First run
        ThreadSafeQueue<std::vector<FileTask>> input_queue1;
        ThreadSafeQueue<std::vector<FileTask>> output_queue1;
        SigningReaderThread reader1({ path }, input_queue1);
        reader1.run();
        KGeneratorThread kgen1(input_queue1, output_queue1);
        kgen1.run();
        auto batch1 = output_queue1.pop();
        ASSERT_TRUE(batch1.has_value());
        std::array<uint64_t, 4> k1 = { batch1->at(0).k[0], batch1->at(0).k[1], batch1->at(0).k[2], batch1->at(0).k[3] };

        // Second run
        ThreadSafeQueue<std::vector<FileTask>> input_queue2;
        ThreadSafeQueue<std::vector<FileTask>> output_queue2;
        SigningReaderThread reader2({ path }, input_queue2);
        reader2.run();
        KGeneratorThread kgen2(input_queue2, output_queue2);
        kgen2.run();
        auto batch2 = output_queue2.pop();
        ASSERT_TRUE(batch2.has_value());
        std::array<uint64_t, 4> k2 = { batch2->at(0).k[0], batch2->at(0).k[1], batch2->at(0).k[2], batch2->at(0).k[3] };

        // k values from two different runs should be different
        EXPECT_NE(k1, k2);
    }

} // namespace ParallelNotary