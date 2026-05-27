#include "pch.h"
#include <filesystem>
#include <fstream>
#include "VerifyPipeline.h"
#include "SigningPipeline.h"
#include "Notary.h"
#include "Keys.h"
#include "Config.h"
#include "TestHelpers.h"


namespace ParallelNotary {

    namespace fs = std::filesystem;

    class VerifyPipelineTest : public ::testing::Test
    {
    protected:
        fs::path temp_dir;
        fs::path signed_dir;
        fs::path output_dir;

        void SetUp() override
        {
            temp_dir = fs::temp_directory_path() / "VerifyPipelineTests";
            signed_dir = fs::temp_directory_path() / "VerifyPipelineTests_signed";
            output_dir = fs::temp_directory_path() / "VerifyPipelineTests_output";
            fs::create_directories(temp_dir);
            fs::create_directories(signed_dir);
            fs::create_directories(output_dir);

            Config config = Config::Default();
            config.max_file_size = 1024;
            config.batch_size = 10;
            config.output_dir = signed_dir.string();
            Notary::SetConfig(config);

            Keys::Load("../../keys.json");
        }

        void TearDown() override
        {
            fs::remove_all(temp_dir);
            fs::remove_all(signed_dir);
            fs::remove_all(output_dir);
        }

        // Helper: signs files and returns paths to the resulting .signed files
        std::vector<std::string> SignFiles(const std::vector<std::string>& paths)
        {
            SigningPipeline pipeline(paths);
            pipeline.Run();

            std::vector<std::string> signed_paths;
            for (const auto& p : paths)
            {
                fs::path signed_path = signed_dir / (fs::path(p).filename().string() + ".signed");
                if (fs::exists(signed_path))
                    signed_paths.push_back(signed_path.string());
            }
            return signed_paths;
        }

        // Helper: read report.csv rows as vector of pairs
        std::vector<std::pair<std::string, std::string>> ReadReport()
        {
            std::ifstream ifs((output_dir / "report.csv").string());
            std::vector<std::pair<std::string, std::string>> rows;
            std::string line;
            std::getline(ifs, line); // skip header

            while (std::getline(ifs, line))
            {
                auto comma = line.find(',');
                if (comma == std::string::npos) continue;
                rows.push_back({ line.substr(0, comma), line.substr(comma + 1) });
            }
            return rows;
        }

        // Helper 
        // call this at the start of every test that needs verified files
        std::vector<std::string> SignAndSwapConfig(const std::vector<std::string>& paths,
            int batch_size = 10)
        {
            // Step 1: sign with signed_dir as output
            Config sign_config = Config::Default();
            sign_config.max_file_size = 1024;
            sign_config.batch_size = batch_size;
            sign_config.output_dir = signed_dir.string();
            Notary::SetConfig(sign_config);

            SigningPipeline sign_pipeline(paths);
            sign_pipeline.Run();

            // Step 2: collect .signed paths
            std::vector<std::string> signed_paths;
            for (const auto& p : paths)
            {
                fs::path sp = signed_dir / (fs::path(p).filename().string() + ".signed");
                if (fs::exists(sp))
                    signed_paths.push_back(sp.string());
            }

            // Step 3: swap config to output_dir for verification
            Config verify_config = Config::Default();
            verify_config.max_file_size = 1024;
            verify_config.batch_size = batch_size;
            verify_config.output_dir = output_dir.string();
            Notary::SetConfig(verify_config);

            return signed_paths;
        }
    };


    // Test 1: Single file 
    // report.csv exists after pipeline runs
    TEST_F(VerifyPipelineTest, SingleFile_ReportExists)
    {
        auto path = CreateTempFile(temp_dir, "file1.txt", "hello world");
        auto signed_paths = SignFiles({ path });

        Config config = Config::Default();
        config.max_file_size = 1024;
        config.batch_size = 10;
        config.output_dir = output_dir.string();
        Notary::SetConfig(config);

        VerifyPipeline pipeline(signed_paths);
        pipeline.Run();

        EXPECT_TRUE(fs::exists(output_dir / "report.csv"));
    }

    // Test 2: Single valid file 
    // report shows pass
    TEST_F(VerifyPipelineTest, SingleValidFile_ReportShowsPass)
    {
        auto path = CreateTempFile(temp_dir, "file1.txt", "hello world");
        auto signed_paths = SignAndSwapConfig({ path });

        VerifyPipeline pipeline(signed_paths);
        pipeline.Run();

        auto rows = ReadReport();
        ASSERT_EQ(rows.size(), 1);
        EXPECT_EQ(rows[0].second, "pass");
    }

    // Test 3: Multiple files 
    // all show pass
    TEST_F(VerifyPipelineTest, MultipleFiles_AllPass)
    {
        std::vector<std::string> paths;
        for (int i = 0; i < 5; i++)
            paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "content"));

        auto signed_paths = SignAndSwapConfig(paths);

        VerifyPipeline pipeline(signed_paths);
        pipeline.Run();

        auto rows = ReadReport();
        ASSERT_EQ(rows.size(), 5);
        for (const auto& row : rows)
            EXPECT_EQ(row.second, "pass");
    }

    // Test 4: Multiple batches 
    // all rows in report
    TEST_F(VerifyPipelineTest, MultipleBatches_AllRowsInReport)
    {
        std::vector<std::string> paths;
        for (int i = 0; i < 7; i++)
            paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "data"));

        auto signed_paths = SignAndSwapConfig(paths, /*batch_size=*/3);

        VerifyPipeline pipeline(signed_paths);
        pipeline.Run();

        auto rows = ReadReport();
        ASSERT_EQ(rows.size(), 7);
        for (const auto& row : rows)
            EXPECT_EQ(row.second, "pass");
    }

    // Test 5: Empty file list 
    // pipeline completes cleanly, report has only header
    TEST_F(VerifyPipelineTest, EmptyFileList_PipelineCompletesCleanly)
    {
        Config config = Config::Default();
        config.max_file_size = 1024;
        config.batch_size = 10;
        config.output_dir = output_dir.string();
        Notary::SetConfig(config);

        VerifyPipeline pipeline({});
        pipeline.Run();

        auto rows = ReadReport();
        EXPECT_EQ(rows.size(), 0);
    }

    // Test 6: Tampered file 
    // report shows fail
    TEST_F(VerifyPipelineTest, TamperedFile_ReportShowsFail)
    {
        auto path = CreateTempFile(temp_dir, "file1.txt", "hello world");
        auto signed_paths = SignAndSwapConfig({ path });
        ASSERT_EQ(signed_paths.size(), 1);

        // Tamper with r 
        // flip first byte
        {
            std::fstream f(signed_paths[0], std::ios::in | std::ios::out | std::ios::binary);
            char byte;
            f.read(&byte, 1);
            byte ^= 0xFF;
            f.seekp(0);
            f.write(&byte, 1);
        }

        VerifyPipeline pipeline(signed_paths);
        pipeline.Run();

        auto rows = ReadReport();
        ASSERT_EQ(rows.size(), 1);
        EXPECT_EQ(rows[0].second, "fail");
    }

    // Test 7: Mixed valid and tampered 
    // correct pass/fail in report
    TEST_F(VerifyPipelineTest, MixedFiles_CorrectPassFailInReport)
    {
        auto path1 = CreateTempFile(temp_dir, "good.txt", "valid content");
        auto path2 = CreateTempFile(temp_dir, "bad.txt", "valid content");

        auto signed_paths = SignAndSwapConfig({ path1, path2 });
        ASSERT_EQ(signed_paths.size(), 2);

        // Tamper with the second file
        {
            std::fstream f(signed_paths[1], std::ios::in | std::ios::out | std::ios::binary);
            char byte;
            f.read(&byte, 1);
            byte ^= 0xFF;
            f.seekp(0);
            f.write(&byte, 1);
        }

        VerifyPipeline pipeline(signed_paths);
        pipeline.Run();

        auto rows = ReadReport();
        ASSERT_EQ(rows.size(), 2);

        int pass_count = 0, fail_count = 0;
        for (const auto& row : rows)
        {
            if (row.second == "pass") pass_count++;
            if (row.second == "fail") fail_count++;
        }
        EXPECT_EQ(pass_count, 1);
        EXPECT_EQ(fail_count, 1);
    }

} // namespace ParallelNotary