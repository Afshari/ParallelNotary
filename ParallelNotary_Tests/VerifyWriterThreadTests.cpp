#include "pch.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include "VerifyWriterThread.h"
#include "VerifyReaderThread.h"
#include "HasherVerifierThread.h"
#include "ThreadSafeQueue.h"
#include "FileIO.h"
#include "Notary.h"
#include "Config.h"
#include "Keys.h"
#include "TestHelpers.h"

namespace ParallelNotary {

    namespace fs = std::filesystem;

    class VerifyWriterThreadTest : public ::testing::Test
    {
    protected:
        fs::path temp_dir;
        fs::path output_dir;

        void SetUp() override
        {
            temp_dir = fs::temp_directory_path() / "VerifyWriterThreadTests";
            output_dir = fs::temp_directory_path() / "VerifyWriterThreadTests_output";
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

        // Helper: builds a verified batch from a signed task
        FileTask CreateVerifiedTask(const std::string& filename,
            const std::string& content,
            bool tamper = false)
        {
            auto path = CreateTempFile(temp_dir, filename + ".txt", content);

            ThreadSafeQueue<std::vector<FileTask>> input_queue;
            ThreadSafeQueue<std::vector<FileTask>> kgen_queue;
            ThreadSafeQueue<std::vector<FileTask>> signed_queue;

            RunPipeline({ path }, input_queue, kgen_queue, signed_queue);

            auto batch = signed_queue.pop();
            auto task = batch->at(0);

            if (tamper)
                task.r[0] ^= 0xDEADBEEFDEADBEEFULL;

            ThreadSafeQueue<std::vector<FileTask>> verify_input;
            ThreadSafeQueue<std::vector<FileTask>> verify_output;

            verify_input.push({ task });
            verify_input.close();

            HasherVerifierThread verifier(verify_input, verify_output);
            verifier.run();

            auto result = verify_output.pop();
            return result->at(0);
        }

        // Helper: read report.csv and return rows as vector of pairs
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
    };

    // Test 1: Single passing task 
    // report.csv written with pass
    TEST_F(VerifyWriterThreadTest, SinglePassingTask_ReportWritten)
    {
        auto task = CreateVerifiedTask("file1", "hello world");

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        input_queue.push({ task });
        input_queue.close();

        VerifyWriterThread writer(input_queue);
        writer.run();

        ASSERT_TRUE(fs::exists(output_dir / "report.csv"));

        auto rows = ReadReport();
        ASSERT_EQ(rows.size(), 1);
        EXPECT_EQ(rows[0].first, "file1.txt");
        EXPECT_EQ(rows[0].second, "pass");
    }

    // Test 2: Single failing task 
    // report.csv written with fail
    TEST_F(VerifyWriterThreadTest, SingleFailingTask_ReportWrittenWithFail)
    {
        auto task = CreateVerifiedTask("file1", "hello world", /*tamper=*/true);

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        input_queue.push({ task });
        input_queue.close();

        VerifyWriterThread writer(input_queue);
        writer.run();

        ASSERT_TRUE(fs::exists(output_dir / "report.csv"));

        auto rows = ReadReport();
        ASSERT_EQ(rows.size(), 1);
        EXPECT_EQ(rows[0].second, "fail");
    }

    // Test 3: Multiple tasks 
    // all rows written correctly
    TEST_F(VerifyWriterThreadTest, MultipleTasks_AllRowsWritten)
    {
        std::vector<FileTask> tasks;
        for (int i = 0; i < 5; i++)
            tasks.push_back(CreateVerifiedTask("f" + std::to_string(i), "content" + std::to_string(i)));

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        input_queue.push(tasks);
        input_queue.close();

        VerifyWriterThread writer(input_queue);
        writer.run();

        auto rows = ReadReport();
        ASSERT_EQ(rows.size(), 5);
        for (const auto& row : rows)
            EXPECT_EQ(row.second, "pass");
    }

    // Test 4: Mix of pass and fail 
    // both statuses written correctly
    TEST_F(VerifyWriterThreadTest, MixedPassAndFail_BothStatusesWritten)
    {
        auto pass_task = CreateVerifiedTask("good", "valid content");
        auto fail_task = CreateVerifiedTask("bad", "valid content", /*tamper=*/true);

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        input_queue.push({ pass_task, fail_task });
        input_queue.close();

        VerifyWriterThread writer(input_queue);
        writer.run();

        auto rows = ReadReport();
        ASSERT_EQ(rows.size(), 2);

        // Find pass and fail rows regardless of order
        int pass_count = 0, fail_count = 0;
        for (const auto& row : rows)
        {
            if (row.second == "pass") pass_count++;
            if (row.second == "fail") fail_count++;
        }
        EXPECT_EQ(pass_count, 1);
        EXPECT_EQ(fail_count, 1);
    }

    // Test 5: Output directory created if it doesn't exist
    TEST_F(VerifyWriterThreadTest, OutputDir_CreatedIfNotExists)
    {
        fs::path new_output = fs::temp_directory_path() / "VerifyWriterTests_new_output";
        fs::remove_all(new_output);

        Config config = Config::Default();
        config.max_file_size = 1024;
        config.batch_size = 10;
        config.output_dir = new_output.string();
        Notary::SetConfig(config);

        auto task = CreateVerifiedTask("file1", "hello");

        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        input_queue.push({ task });
        input_queue.close();

        VerifyWriterThread writer(input_queue);
        writer.run();

        EXPECT_TRUE(fs::exists(new_output));
        EXPECT_TRUE(fs::exists(new_output / "report.csv"));

        fs::remove_all(new_output);
    }

    // Test 6: Report has correct CSV header
    TEST_F(VerifyWriterThreadTest, Report_HasCorrectHeader)
    {
        ThreadSafeQueue<std::vector<FileTask>> input_queue;
        input_queue.close();

        VerifyWriterThread writer(input_queue);
        writer.run();

        std::ifstream ifs((output_dir / "report.csv").string());
        ASSERT_TRUE(ifs.is_open());

        std::string header;
        std::getline(ifs, header);
        EXPECT_EQ(header, "filename,status");
    }

    // Test 7: Multiple batches 
    // all rows appear in report
    TEST_F(VerifyWriterThreadTest, MultipleBatches_AllRowsInReport)
    {
        Config config = Config::Default();
        config.batch_size = 3;
        config.max_file_size = 1024;
        config.output_dir = output_dir.string();
        Notary::SetConfig(config);

        ThreadSafeQueue<std::vector<FileTask>> input_queue;

        for (int b = 0; b < 3; b++)
        {
            std::vector<FileTask> batch;
            for (int i = 0; i < 3; i++)
                batch.push_back(CreateVerifiedTask("f" + std::to_string(b * 3 + i), "data"));
            input_queue.push(std::move(batch));
        }
        input_queue.close();

        VerifyWriterThread writer(input_queue);
        writer.run();

        auto rows = ReadReport();
        EXPECT_EQ(rows.size(), 9);
        for (const auto& row : rows)
            EXPECT_EQ(row.second, "pass");
    }

} // namespace ParallelNotary