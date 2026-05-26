#include "pch.h"
#include <filesystem>
#include <fstream>
#include "SigningWriterThread.h"
#include "SigningReaderThread.h"
#include "KGeneratorThread.h"
#include "HasherSignerThread.h"
#include "ThreadSafeQueue.h"
#include "FileIO.h"
#include "Notary.h"
#include "Config.h"
#include "Keys.h"
#include "TestHelpers.h"

namespace ParallelNotary {

    namespace fs = std::filesystem;

    class SigningWriterThreadTest : public ::testing::Test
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

            Keys::Load("../../keys.json");
        }

        void TearDown() override
        {
            fs::remove_all(temp_dir);
            fs::remove_all(output_dir);
        }
    };

    // Test 1: Single signed file gets written to output dir
    TEST_F(SigningWriterThreadTest, SingleFile_WrittenToDisk)
    {
        auto path = CreateTempFile(temp_dir, "file1.txt", "hello world");

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
        ThreadSafeQueue<std::vector<FileTask>> signer_queue;

        RunPipeline({ path }, input_queue, kgen_queue, signer_queue);

        SigningWriterThread writer(signer_queue);
        writer.run();

        EXPECT_TRUE(fs::exists(output_dir / "file1.txt.signed"));
    }

    // Test 2: Multiple files 
    // all written to output dir
    TEST_F(SigningWriterThreadTest, MultipleFiles_AllWrittenToDisk)
    {
        std::vector<std::string> paths;
        for (int i = 0; i < 5; i++)
            paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "content"));

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
        ThreadSafeQueue<std::vector<FileTask>> signer_queue;

        RunPipeline(paths, input_queue, kgen_queue, signer_queue);

        SigningWriterThread writer(signer_queue);
        writer.run();

        for (int i = 0; i < 5; i++)
        {
            fs::path expected = output_dir / ("f" + std::to_string(i) + ".txt.signed");
            EXPECT_TRUE(fs::exists(expected));
        }
    }

    // Test 3: File with FileReadError is not written to disk
    TEST_F(SigningWriterThreadTest, FileReadError_NotWrittenToDisk)
    {
        std::vector<std::string> paths = { (temp_dir / "doesnotexist.txt").string() };

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
        ThreadSafeQueue<std::vector<FileTask>> signer_queue;

        RunPipeline(paths, input_queue, kgen_queue, signer_queue);

        SigningWriterThread writer(signer_queue);
        writer.run();

        EXPECT_FALSE(fs::exists(output_dir / "doesnotexist.txt.signed"));
    }

    // Test 4: Output directory is created if it doesn't exist
    TEST_F(SigningWriterThreadTest, OutputDir_CreatedIfNotExists)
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

        SigningWriterThread writer(signer_queue);
        writer.run();

        EXPECT_TRUE(fs::exists(new_output_dir));
        EXPECT_TRUE(fs::exists(new_output_dir / "file1.txt.signed"));

        fs::remove_all(new_output_dir);
    }

    // Test 5: Written file is not empty
    TEST_F(SigningWriterThreadTest, WrittenFile_IsNotEmpty)
    {
        auto path = CreateTempFile(temp_dir, "file1.txt", "hello world");

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
        ThreadSafeQueue<std::vector<FileTask>> signer_queue;

        RunPipeline({ path }, input_queue, kgen_queue, signer_queue);

        SigningWriterThread writer(signer_queue);
        writer.run();

        fs::path expected = output_dir / "file1.txt.signed";
        ASSERT_TRUE(fs::exists(expected));
        EXPECT_GT(fs::file_size(expected), 0);
    }

    // Test 6: Written file has correct format [r:32][s:32][data]
    TEST_F(SigningWriterThreadTest, WrittenFile_HasCorrectFormat)
    {
        std::string content = "hello world";
        auto path = CreateTempFile(temp_dir, "file1.txt", content);

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
        ThreadSafeQueue<std::vector<FileTask>> signer_queue;

        RunPipeline({ path }, input_queue, kgen_queue, signer_queue);

        SigningWriterThread writer(signer_queue);
        writer.run();

        fs::path output = output_dir / "file1.txt.signed";
        ASSERT_TRUE(fs::exists(output));

        // File size must be exactly 32 + 32 + original data size
        uint64_t expected_size = 32 + 32 + content.size();
        EXPECT_EQ(fs::file_size(output), expected_size);

        // Read back and verify structure
        auto data = FileIO::ReadFile(output.string(), 1088);
        ASSERT_EQ(data.size(), expected_size);

        // r and s must not be all zeros
        bool r_nonzero = false, s_nonzero = false;
        for (int i = 0; i < 32; i++) r_nonzero |= (data[i] != 0);
        for (int i = 32; i < 64; i++) s_nonzero |= (data[i] != 0);
        EXPECT_TRUE(r_nonzero);
        EXPECT_TRUE(s_nonzero);

        // Original data must match
        std::vector<uint8_t> original(data.begin() + 64, data.end());
        std::string recovered(original.begin(), original.end());
        EXPECT_EQ(recovered, content);
    }

} // namespace ParallelNotary