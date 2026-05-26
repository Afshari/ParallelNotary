#include "pch.h"
#include <filesystem>
#include <fstream>
#include <cstring>
#include "Config.h"
#include "Notary.h"
#include "TestHelpers.h"
#include "VerifyReaderThread.h"
#include "ThreadSafeQueue.h"


namespace ParallelNotary {

    class VerifyReaderThreadTest : public ::testing::Test
    {
    protected:
        fs::path temp_dir;

        void SetUp() override
        {
            temp_dir = fs::temp_directory_path() / "VerifyReaderThreadTests";
            fs::create_directories(temp_dir);

            Config config = Config::Default();
            config.batch_size = 10;
            Notary::SetConfig(config);
        }

        void TearDown() override
        {
            fs::remove_all(temp_dir);
        }

        // Helper: creates a valid .signed file with known r, s, and data
        std::string CreateSignedFile(const std::string& filename,
            const uint64_t r[4], const uint64_t s[4],
            const std::vector<uint8_t>& data)
        {
            fs::path path = temp_dir / filename;
            std::ofstream ofs(path, std::ios::binary);
            ofs.write(reinterpret_cast<const char*>(r), 32);
            ofs.write(reinterpret_cast<const char*>(s), 32);
            ofs.write(reinterpret_cast<const char*>(data.data()), data.size());
            return path.string();
        }
    };

    // Test 1: Single valid .signed file 
    // r, s, data extracted correctly
    TEST_F(VerifyReaderThreadTest, SingleFile_RSAndDataExtractedCorrectly)
    {
        uint64_t r[4] = { 1, 2, 3, 4 };
        uint64_t s[4] = { 5, 6, 7, 8 };
        std::vector<uint8_t> data = { 'h', 'e', 'l', 'l', 'o' };

        auto path = CreateSignedFile("file1.signed", r, s, data);

        ThreadSafeQueue<std::vector<FileTask>> queue;
        VerifyReaderThread reader({ path }, queue);
        reader.run();

        auto batch = queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 1);

        const auto& task = batch->at(0);
        EXPECT_EQ(task.filepath, path);
        EXPECT_EQ(task.status, FileTaskStatus::Success);
        EXPECT_EQ(std::memcmp(task.r, r, 32), 0);
        EXPECT_EQ(std::memcmp(task.s, s, 32), 0);
        EXPECT_EQ(task.data, data);

        auto next = queue.pop();
        EXPECT_FALSE(next.has_value());
    }

    // Test 2: Multiple files fit in one batch
    TEST_F(VerifyReaderThreadTest, MultipleFiles_FitInOneBatch)
    {
        uint64_t r[4] = { 1, 0, 0, 0 };
        uint64_t s[4] = { 2, 0, 0, 0 };
        std::vector<uint8_t> data = { 'a', 'b', 'c' };

        std::vector<std::string> paths;
        for (int i = 0; i < 5; i++)
            paths.push_back(CreateSignedFile("f" + std::to_string(i) + ".signed", r, s, data));

        ThreadSafeQueue<std::vector<FileTask>> queue;
        VerifyReaderThread reader(paths, queue);
        reader.run();

        auto batch = queue.pop();
        ASSERT_TRUE(batch.has_value());
        EXPECT_EQ(batch->size(), 5);

        auto next = queue.pop();
        EXPECT_FALSE(next.has_value());
    }

    // Test 3: Files split across multiple batches
    TEST_F(VerifyReaderThreadTest, FilesSpanMultipleBatches)
    {
        uint64_t r[4] = { 9, 0, 0, 0 };
        uint64_t s[4] = { 7, 0, 0, 0 };
        std::vector<uint8_t> data = { 'x' };

        Config config = Config::Default();
        config.batch_size = 3;
        Notary::SetConfig(config);

        std::vector<std::string> paths;
        for (int i = 0; i < 7; i++)
            paths.push_back(CreateSignedFile("f" + std::to_string(i) + ".signed", r, s, data));

        ThreadSafeQueue<std::vector<FileTask>> queue;
        VerifyReaderThread reader(paths, queue);
        reader.run();

        auto batch1 = queue.pop();
        ASSERT_TRUE(batch1.has_value());
        EXPECT_EQ(batch1->size(), 3);

        auto batch2 = queue.pop();
        ASSERT_TRUE(batch2.has_value());
        EXPECT_EQ(batch2->size(), 3);

        auto batch3 = queue.pop();
        ASSERT_TRUE(batch3.has_value());
        EXPECT_EQ(batch3->size(), 1);

        auto next = queue.pop();
        EXPECT_FALSE(next.has_value());
    }

    // Test 4: Non-existent file gets FileReadError
    TEST_F(VerifyReaderThreadTest, NonExistentFile_GetsFileReadError)
    {
        std::vector<std::string> paths = { (temp_dir / "ghost.signed").string() };

        ThreadSafeQueue<std::vector<FileTask>> queue;
        VerifyReaderThread reader(paths, queue);
        reader.run();

        auto batch = queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 1);
        EXPECT_EQ(batch->at(0).status, FileTaskStatus::FileReadError);
    }

    // Test 5: File too short to contain header (< 64 bytes) gets FileReadError
    TEST_F(VerifyReaderThreadTest, FileTooShort_GetsFileReadError)
    {
        fs::path path = temp_dir / "short.signed";
        std::ofstream ofs(path, std::ios::binary);
        ofs.write("tooshort", 8);  // Only 8 bytes, not enough for 64-byte header

        ThreadSafeQueue<std::vector<FileTask>> queue;
        VerifyReaderThread reader({ path.string() }, queue);
        reader.run();

        auto batch = queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 1);
        EXPECT_EQ(batch->at(0).status, FileTaskStatus::FileReadError);
        EXPECT_TRUE(batch->at(0).data.empty());
    }

    // Test 6: Empty file list 
    // queue closes immediately
    TEST_F(VerifyReaderThreadTest, EmptyFileList_QueueClosesImmediately)
    {
        ThreadSafeQueue<std::vector<FileTask>> queue;
        VerifyReaderThread reader({}, queue);
        reader.run();

        auto batch = queue.pop();
        EXPECT_FALSE(batch.has_value());
    }

    // Test 7: File count exactly equals batch size 
    // one full batch, no leftover
    TEST_F(VerifyReaderThreadTest, ExactBatchSize_OneFullBatch)
    {
        uint64_t r[4] = { 1, 1, 1, 1 };
        uint64_t s[4] = { 2, 2, 2, 2 };
        std::vector<uint8_t> data = { 'z' };

        Config config = Config::Default();
        config.batch_size = 4;
        Notary::SetConfig(config);

        std::vector<std::string> paths;
        for (int i = 0; i < 4; i++)
            paths.push_back(CreateSignedFile("f" + std::to_string(i) + ".signed", r, s, data));

        ThreadSafeQueue<std::vector<FileTask>> queue;
        VerifyReaderThread reader(paths, queue);
        reader.run();

        auto batch = queue.pop();
        ASSERT_TRUE(batch.has_value());
        EXPECT_EQ(batch->size(), 4);

        auto next = queue.pop();
        EXPECT_FALSE(next.has_value());
    }

    // Test 8: File with only header and no data 
    // data should be empty, r/s valid
    TEST_F(VerifyReaderThreadTest, FileWithHeaderOnly_EmptyData)
    {
        uint64_t r[4] = { 3, 3, 3, 3 };
        uint64_t s[4] = { 4, 4, 4, 4 };
        std::vector<uint8_t> empty_data = {};

        auto path = CreateSignedFile("header_only.signed", r, s, empty_data);

        ThreadSafeQueue<std::vector<FileTask>> queue;
        VerifyReaderThread reader({ path }, queue);
        reader.run();

        auto batch = queue.pop();
        ASSERT_TRUE(batch.has_value());
        ASSERT_EQ(batch->size(), 1);

        const auto& task = batch->at(0);
        EXPECT_EQ(task.status, FileTaskStatus::Success);
        EXPECT_EQ(std::memcmp(task.r, r, 32), 0);
        EXPECT_EQ(std::memcmp(task.s, s, 32), 0);
        EXPECT_TRUE(task.data.empty());
    }

}