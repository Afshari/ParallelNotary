#include "pch.h"
#include <filesystem>
#include "Pipeline.h"
#include "Notary.h"
#include "Keys.h"
#include "Config.h"
#include "TestHelpers.h"

namespace fs = std::filesystem;

class PipelineTest : public ::testing::Test
{
protected:
    fs::path temp_dir;
    fs::path output_dir;

    void SetUp() override
    {
        temp_dir = fs::temp_directory_path() / "PipelineTests";
        output_dir = fs::temp_directory_path() / "PipelineTests_output";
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

// Test 1: Single file — signed output exists
TEST_F(PipelineTest, SingleFile_OutputExists)
{
    auto path = CreateTempFile(temp_dir, "file1.txt", "hello world");

    Pipeline pipeline({ path });
    pipeline.Run();

    EXPECT_TRUE(fs::exists(output_dir / "file1.txt.signed"));
}

// Test 2: Multiple files — all signed outputs exist
TEST_F(PipelineTest, MultipleFiles_AllOutputsExist)
{
    std::vector<std::string> paths;
    for (int i = 0; i < 5; i++)
        paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "content"));

    Pipeline pipeline(paths);
    pipeline.Run();

    for (int i = 0; i < 5; i++)
        EXPECT_TRUE(fs::exists(output_dir / ("f" + std::to_string(i) + ".txt.signed")));
}

// Test 3: File that doesn't exist — no output, pipeline completes cleanly
TEST_F(PipelineTest, MissingFile_PipelineCompletesCleanly)
{
    std::vector<std::string> paths = { (temp_dir / "doesnotexist.txt").string() };

    Pipeline pipeline(paths);
    pipeline.Run();

    EXPECT_FALSE(fs::exists(output_dir / "doesnotexist.txt.signed"));
}

// Test 4: Multiple batches — all outputs exist
TEST_F(PipelineTest, MultipleBatches_AllOutputsExist)
{
    Config config = Config::Default();
    config.max_file_size = 1024;
    config.batch_size = 3;
    config.output_dir = output_dir.string();
    Notary::SetConfig(config);

    std::vector<std::string> paths;
    for (int i = 0; i < 7; i++)
        paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "data"));

    Pipeline pipeline(paths);
    pipeline.Run();

    for (int i = 0; i < 7; i++)
        EXPECT_TRUE(fs::exists(output_dir / ("f" + std::to_string(i) + ".txt.signed")));
}

// Test 5: Empty file list — pipeline completes cleanly
TEST_F(PipelineTest, EmptyFileList_PipelineCompletesCleanly)
{
    Pipeline pipeline({});
    pipeline.Run();

    // Output dir should be empty
    EXPECT_TRUE(fs::is_empty(output_dir));
}

// Test 6: Output files are not empty
TEST_F(PipelineTest, OutputFiles_AreNotEmpty)
{
    auto path = CreateTempFile(temp_dir, "file1.txt", "hello world");

    Pipeline pipeline({ path });
    pipeline.Run();

    fs::path expected = output_dir / "file1.txt.signed";
    ASSERT_TRUE(fs::exists(expected));
    EXPECT_GT(fs::file_size(expected), 0);
}

// Test 7: Mixed valid and invalid files — valid ones get signed
TEST_F(PipelineTest, MixedFiles_ValidOnesGetSigned)
{
    auto path1 = CreateTempFile(temp_dir, "file1.txt", "hello");
    auto path2 = (temp_dir / "doesnotexist.txt").string();
    auto path3 = CreateTempFile(temp_dir, "file3.txt", "world");

    Pipeline pipeline({ path1, path2, path3 });
    pipeline.Run();

    EXPECT_TRUE(fs::exists(output_dir / "file1.txt.signed"));
    EXPECT_FALSE(fs::exists(output_dir / "doesnotexist.txt.signed"));
    EXPECT_TRUE(fs::exists(output_dir / "file3.txt.signed"));
}