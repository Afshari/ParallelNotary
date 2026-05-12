#include "pch.h"
#include <filesystem>
#include <fstream>
#include "WriterThread.h"
#include "ReaderThread.h"
#include "KGeneratorThread.h"
#include "HasherSignerThread.h"
#include "ThreadSafeQueue.h"
#include "Notary.h"
#include "Config.h"
#include "Keys.h"
#include "TestHelpers.h"

namespace fs = std::filesystem;

class WriterThreadTest : public ::testing::Test
{
protected:
    fs::path temp_dir;
    fs::path output_dir;

    void SetUp() override
    {
        temp_dir = fs::temp_directory_path() / "WriterThreadTests";
        output_dir = fs::temp_directory_path() / "WriterThreadTests_output";
        fs::create_directories(temp_dir);
        fs::create_directories(output_dir);

        Config config = Config::Default();
        config.max_file_size = 1024;
        config.batch_size = 10;
        config.output_dir = output_dir.string();
        Notary::SetConfig(config);

        Keys::Load("..\\..\\keys.json");
    }

    void TearDown() override
    {
        fs::remove_all(temp_dir);
        fs::remove_all(output_dir);
    }
};

// Test 1: Single signed file gets written to output dir
TEST_F(WriterThreadTest, SingleFile_WrittenToDisk)
{
    auto path = CreateTempFile(temp_dir, "file1.txt", "hello world");

    ThreadSafeQueue<std::vector<FileTask>> input_queue;
    ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
    ThreadSafeQueue<std::vector<FileTask>> signer_queue;

    RunPipeline({ path }, input_queue, kgen_queue, signer_queue);

    WriterThread writer(signer_queue);
    writer.run();

    EXPECT_TRUE(fs::exists(output_dir / "file1.txt.signed"));
}

// Test 2: Multiple files — all written to output dir
TEST_F(WriterThreadTest, MultipleFiles_AllWrittenToDisk)
{
    std::vector<std::string> paths;
    for (int i = 0; i < 5; i++)
        paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "content"));

    ThreadSafeQueue<std::vector<FileTask>> input_queue;
    ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
    ThreadSafeQueue<std::vector<FileTask>> signer_queue;

    RunPipeline(paths, input_queue, kgen_queue, signer_queue);

    WriterThread writer(signer_queue);
    writer.run();

    for (int i = 0; i < 5; i++)
    {
        fs::path expected = output_dir / ("f" + std::to_string(i) + ".txt.signed");
        EXPECT_TRUE(fs::exists(expected));
    }
}

// Test 3: File with FileReadError is not written to disk
TEST_F(WriterThreadTest, FileReadError_NotWrittenToDisk)
{
    std::vector<std::string> paths = { (temp_dir / "doesnotexist.txt").string() };

    ThreadSafeQueue<std::vector<FileTask>> input_queue;
    ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
    ThreadSafeQueue<std::vector<FileTask>> signer_queue;

    RunPipeline(paths, input_queue, kgen_queue, signer_queue);

    WriterThread writer(signer_queue);
    writer.run();

    EXPECT_FALSE(fs::exists(output_dir / "doesnotexist.txt.signed"));
}

// Test 4: Output directory is created if it doesn't exist
TEST_F(WriterThreadTest, OutputDir_CreatedIfNotExists)
{
    fs::path new_output_dir = fs::temp_directory_path() / "WriterThreadTests_new_output";
    fs::remove_all(new_output_dir);

    Config config = Config::Default();
    config.max_file_size = 1024;
    config.batch_size = 10;
    config.output_dir = new_output_dir.string();
    Notary::SetConfig(config);

    auto path = CreateTempFile(temp_dir, "file1.txt", "hello");

    ThreadSafeQueue<std::vector<FileTask>> input_queue;
    ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
    ThreadSafeQueue<std::vector<FileTask>> signer_queue;

    RunPipeline({ path }, input_queue, kgen_queue, signer_queue);

    WriterThread writer(signer_queue);
    writer.run();

    EXPECT_TRUE(fs::exists(new_output_dir));
    EXPECT_TRUE(fs::exists(new_output_dir / "file1.txt.signed"));

    fs::remove_all(new_output_dir);
}

// Test 5: Written file is not empty
TEST_F(WriterThreadTest, WrittenFile_IsNotEmpty)
{
    auto path = CreateTempFile(temp_dir, "file1.txt", "hello world");

    ThreadSafeQueue<std::vector<FileTask>> input_queue;
    ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
    ThreadSafeQueue<std::vector<FileTask>> signer_queue;

    RunPipeline({ path }, input_queue, kgen_queue, signer_queue);

    WriterThread writer(signer_queue);
    writer.run();

    fs::path expected = output_dir / "file1.txt.signed";
    ASSERT_TRUE(fs::exists(expected));
    EXPECT_GT(fs::file_size(expected), 0);
}