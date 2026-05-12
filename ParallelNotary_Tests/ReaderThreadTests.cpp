#include "pch.h"
#include <filesystem>
#include <fstream>
#include "Config.h"
#include "Notary.h"
#include "TestHelpers.h"
#include "ReaderThread.h"
#include "ThreadSafeQueue.h"


class ReaderThreadTest : public ::testing::Test
{
protected:
    fs::path temp_dir;

    void SetUp() override
    {
        temp_dir = fs::temp_directory_path() / "ReaderThreadTests";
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

// Test 1: Single file — one batch pushed, queue closes
TEST_F(ReaderThreadTest, SingleFile_OneBatchPushed)
{
    auto path = CreateTempFile(temp_dir, "file1.txt", "hello");

    ThreadSafeQueue<std::vector<FileTask>> queue;
    ReaderThread reader({ path }, queue);
    reader.run();

    auto batch = queue.pop();
    ASSERT_TRUE(batch.has_value());
    ASSERT_EQ(batch->size(), 1);
    EXPECT_EQ(batch->at(0).filepath, path);
    EXPECT_FALSE(batch->at(0).data.empty());
    EXPECT_EQ(batch->at(0).status, FileTaskStatus::Pending);

    auto next = queue.pop();
    EXPECT_FALSE(next.has_value());
}

// Test 2: Multiple files fit in one batch
TEST_F(ReaderThreadTest, MultipleFiles_FitInOneBatch)
{
    std::vector<std::string> paths;
    for (int i = 0; i < 5; i++)
        paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "data" + std::to_string(i)));

    ThreadSafeQueue<std::vector<FileTask>> queue;
    ReaderThread reader(paths, queue);
    reader.run();

    auto batch = queue.pop();
    ASSERT_TRUE(batch.has_value());
    EXPECT_EQ(batch->size(), 5);

    auto next = queue.pop();
    EXPECT_FALSE(next.has_value());
}

// Test 3: Files split into multiple batches
TEST_F(ReaderThreadTest, FilesSpanMultipleBatches)
{
    std::vector<std::string> paths;
    for (int i = 0; i < 7; i++)
        paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "content"));

    // Override batch_size for this specific test
    Config config = Config::Default();
    config.batch_size = 3;
    Notary::SetConfig(config);

    ThreadSafeQueue<std::vector<FileTask>> queue;
    ReaderThread reader(paths, queue);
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

// Test 4: File that doesn't exist gets FileReadError status
TEST_F(ReaderThreadTest, NonExistentFile_GetsFileReadError)
{
    std::vector<std::string> paths = { (temp_dir / "doesnotexist.txt").string() };

    ThreadSafeQueue<std::vector<FileTask>> queue;
    ReaderThread reader(paths, queue);
    reader.run();

    auto batch = queue.pop();
    ASSERT_TRUE(batch.has_value());
    ASSERT_EQ(batch->size(), 1);
    EXPECT_EQ(batch->at(0).status, FileTaskStatus::FileReadError);
    EXPECT_TRUE(batch->at(0).data.empty());
}

// Test 5: File exceeding max_file_size gets FileReadError status
TEST_F(ReaderThreadTest, OversizedFile_GetsFileReadError)
{
    auto path = CreateTempFile(temp_dir, "big.txt", "this is too long");

    // Override max_file_size for this specific test
    Config config = Config::Default();
    config.max_file_size = 4;
    Notary::SetConfig(config);

    ThreadSafeQueue<std::vector<FileTask>> queue;
    ReaderThread reader({ path }, queue);
    reader.run();

    auto batch = queue.pop();
    ASSERT_TRUE(batch.has_value());
    ASSERT_EQ(batch->size(), 1);
    EXPECT_EQ(batch->at(0).status, FileTaskStatus::FileReadError);
}

// Test 6: Empty file list — queue closes immediately
TEST_F(ReaderThreadTest, EmptyFileList_QueueClosesImmediately)
{
    ThreadSafeQueue<std::vector<FileTask>> queue;
    ReaderThread reader({}, queue);
    reader.run();

    auto batch = queue.pop();
    EXPECT_FALSE(batch.has_value());
}

// Test 7: File count exactly equals batch size — one full batch, no leftover
TEST_F(ReaderThreadTest, ExactBatchSize_OneFullBatch)
{
    std::vector<std::string> paths;
    for (int i = 0; i < 4; i++)
        paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "hi"));

    ThreadSafeQueue<std::vector<FileTask>> queue;
    ReaderThread reader(paths, queue);
    reader.run();

    auto batch = queue.pop();
    ASSERT_TRUE(batch.has_value());
    EXPECT_EQ(batch->size(), 4);

    auto next = queue.pop();
    EXPECT_FALSE(next.has_value());
}