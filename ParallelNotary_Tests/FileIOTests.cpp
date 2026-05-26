#include "pch.h"
#include "cpu/GPUMath.h"
#include "FileIO.h"
#include "Notary.h"
#include "TestHelpers.h"

namespace ParallelNotary {
    TEST(FileIOTests, ReadFile_TooLarge)
    {
        // Create a file larger than MAX_FILE_SIZE (1024 bytes)
        std::string filepath = GetTestDataPath("hash/too_large.bin");
        std::vector<uint8_t> large_data(2048, 0xAB);
        FileIO::WriteFile(filepath, large_data);

        // Should return empty vector
        std::vector<uint8_t> result = FileIO::ReadFile(filepath, Notary::GetConfig().max_file_size);
        EXPECT_EQ(result.size(), 0);
    }

    TEST(FileIOTests, ReadFile_NotFound)
    {
        std::vector<uint8_t> result = FileIO::ReadFile(GetTestDataPath("hash/nonexistent.bin"),
            Notary::GetConfig().max_file_size);
        EXPECT_EQ(result.size(), 0);
    }

    TEST(FileIOTests, ReadFile_CorrectContent)
    {
        // Write known content then read it back
        std::string filepath = GetTestDataPath("hash/test_content.bin");
        std::vector<uint8_t> original = { 0x01, 0x02, 0x03, 0x04, 0x05 };
        FileIO::WriteFile(filepath, original);

        std::vector<uint8_t> result = FileIO::ReadFile(filepath, Notary::GetConfig().max_file_size);

        ASSERT_EQ(result.size(), 5);
        EXPECT_EQ(result[0], 0x01);
        EXPECT_EQ(result[1], 0x02);
        EXPECT_EQ(result[2], 0x03);
        EXPECT_EQ(result[3], 0x04);
        EXPECT_EQ(result[4], 0x05);
    }

    TEST(FileIOTests, ReadFile_CorrectSize)
    {
        std::string filepath = GetTestDataPath("hash/test_receipt.txt");

        // Get actual file size from filesystem 
        // platform independent
        uint64_t actual_size = std::filesystem::file_size(filepath);

        std::vector<uint8_t> result = FileIO::ReadFile(filepath,
            Notary::GetConfig().max_file_size);
        EXPECT_EQ(result.size(), actual_size);
    }

    TEST(FileIOTests, ReadFile_TextFile)
    {
        std::string filepath = GetTestDataPath("hash/test_receipt.txt");
        uint64_t actual_size = std::filesystem::file_size(filepath);
        std::vector<uint8_t> data = FileIO::ReadFile(filepath, Notary::GetConfig().max_file_size);
        EXPECT_EQ(data.size(), actual_size);
        EXPECT_FALSE(data.empty());
    }

} // namespace ParallelNotary
