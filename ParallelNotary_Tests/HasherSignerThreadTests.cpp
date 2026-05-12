#include "pch.h"
#include <filesystem>
#include <fstream>
#include "HasherSignerThread.h"
#include "ReaderThread.h"
#include "Notary.h"
#include "ThreadSafeQueue.h"
#include "TestHelpers.h"


// Known test keys from ECDSATests
static uint64_t h_privkey[4] = {
    0x9012345678901234ULL,
    0x3456789012345678ULL,
    0x7890123456789012ULL,
    0x1234567890123456ULL
};

static uint64_t h_k[4] = {
    0x0fedcba987654321ULL,
    0x0fedcba987654321ULL,
    0x0fedcba987654321ULL,
    0x0fedcba987654321ULL
};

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
    }

    void TearDown() override
    {
        fs::remove_all(temp_dir);
    }
};

//// Test 1: Single valid file gets signed — r and s are non-zero
//TEST_F(HasherSignerThreadTest, SingleFile_GetsSignedSuccessfully)
//{
//    auto path = CreateTempFile(temp_dir, "file1.txt", "hello world");
//
//    ThreadSafeQueue<std::vector<FileTask>> input_queue;
//    ThreadSafeQueue<std::vector<FileTask>> output_queue;
//
//    ReaderThread reader({ path }, 10, 1024, input_queue);
//    reader.run();
//
//    HasherSignerThread signer(input_queue, output_queue, h_privkey, h_k);
//    signer.run();
//
//    auto batch = output_queue.pop();
//    ASSERT_TRUE(batch.has_value());
//    ASSERT_EQ(batch->size(), 1);
//
//    const auto& task = batch->at(0);
//    EXPECT_EQ(task.status, FileTaskStatus::Success);
//
//    // r and s should be non-zero
//    bool r_nonzero = false, s_nonzero = false;
//    for (int i = 0; i < 4; i++)
//    {
//        if (task.r[i] != 0) r_nonzero = true;
//        if (task.s[i] != 0) s_nonzero = true;
//    }
//    EXPECT_TRUE(r_nonzero);
//    EXPECT_TRUE(s_nonzero);
//
//    // Queue should be closed
//    auto next = output_queue.pop();
//    EXPECT_FALSE(next.has_value());
//}
//
//// Test 2: Multiple files — all get signed
//TEST_F(HasherSignerThreadTest, MultipleFiles_AllGetSigned)
//{
//    std::vector<std::string> paths;
//    for (int i = 0; i < 5; i++)
//        paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "content" + std::to_string(i)));
//
//    ThreadSafeQueue<std::vector<FileTask>> input_queue;
//    ThreadSafeQueue<std::vector<FileTask>> output_queue;
//
//    ReaderThread reader(paths, 10, 1024, input_queue);
//    reader.run();
//
//    HasherSignerThread signer(input_queue, output_queue, h_privkey, h_k);
//    signer.run();
//
//    auto batch = output_queue.pop();
//    ASSERT_TRUE(batch.has_value());
//    ASSERT_EQ(batch->size(), 5);
//
//    for (const auto& task : *batch)
//        EXPECT_EQ(task.status, FileTaskStatus::Success);
//
//    auto next = output_queue.pop();
//    EXPECT_FALSE(next.has_value());
//}
//
//// Test 3: File with FileReadError is passed through — not signed
//TEST_F(HasherSignerThreadTest, FileReadError_PassedThrough_NotSigned)
//{
//    std::vector<std::string> paths = { (temp_dir / "doesnotexist.txt").string() };
//
//    ThreadSafeQueue<std::vector<FileTask>> input_queue;
//    ThreadSafeQueue<std::vector<FileTask>> output_queue;
//
//    ReaderThread reader(paths, 10, 1024, input_queue);
//    reader.run();
//
//    HasherSignerThread signer(input_queue, output_queue, h_privkey, h_k);
//    signer.run();
//
//    auto batch = output_queue.pop();
//    ASSERT_TRUE(batch.has_value());
//    ASSERT_EQ(batch->size(), 1);
//    EXPECT_EQ(batch->at(0).status, FileTaskStatus::FileReadError);
//
//    // r and s should still be zero — not signed
//    for (int i = 0; i < 4; i++)
//    {
//        EXPECT_EQ(batch->at(0).r[i], 0);
//        EXPECT_EQ(batch->at(0).s[i], 0);
//    }
//}
//
//// Test 4: Multiple batches — all processed
//TEST_F(HasherSignerThreadTest, MultipleBatches_AllProcessed)
//{
//    std::vector<std::string> paths;
//    for (int i = 0; i < 7; i++)
//        paths.push_back(CreateTempFile(temp_dir, "f" + std::to_string(i) + ".txt", "data"));
//
//    ThreadSafeQueue<std::vector<FileTask>> input_queue;
//    ThreadSafeQueue<std::vector<FileTask>> output_queue;
//
//    ReaderThread reader(paths, 3, 1024, input_queue);
//    reader.run();
//
//    HasherSignerThread signer(input_queue, output_queue, h_privkey, h_k);
//    signer.run();
//
//    int total = 0;
//    while (true)
//    {
//        auto batch = output_queue.pop();
//        if (!batch.has_value()) break;
//        total += (int)batch->size();
//        for (const auto& task : *batch)
//            EXPECT_EQ(task.status, FileTaskStatus::Success);
//    }
//
//    EXPECT_EQ(total, 7);
//}
//
//// Test 5: Signed result is verifiable with public key
//TEST_F(HasherSignerThreadTest, SignedFile_VerifiesCorrectly)
//{
//    auto path = CreateTempFile(temp_dir, "verify.txt", "hello world");
//
//    ThreadSafeQueue<std::vector<FileTask>> input_queue;
//    ThreadSafeQueue<std::vector<FileTask>> output_queue;
//
//    ReaderThread reader({ path }, 10, 1024, input_queue);
//    reader.run();
//
//    HasherSignerThread signer(input_queue, output_queue, h_privkey, h_k);
//    signer.run();
//
//    auto batch = output_queue.pop();
//    ASSERT_TRUE(batch.has_value());
//
//    auto& task = batch->at(0);
//    EXPECT_EQ(task.status, FileTaskStatus::Success);
//
//    // Verify using Notary::VerifyBatch
//    auto results = Notary::VerifyBatch(*batch, h_pubkey_x, h_pubkey_y);
//    ASSERT_EQ(results.size(), 1);
//    EXPECT_EQ(results[0].verify_result, 1U);
//}