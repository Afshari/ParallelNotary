#include "pch.h"
#include "TestHelpers.h"
#include "Config.h"

namespace ParallelNotary {

    TEST(ConfigTests, LoadConfig_ValidFile)
    {
        Config config = Config::Load("../../config.json");

        EXPECT_EQ(config.max_file_size, 1024U);
        EXPECT_EQ(config.batch_size, 5000U);
        EXPECT_EQ(config.threads_per_block, 32U);
        EXPECT_EQ(config.test_data_dir, "test_data");
        EXPECT_EQ(config.output_dir, "output");
        EXPECT_EQ(config.input_dir, "input");
    }

    TEST(ConfigTests, LoadConfig_FileNotFound)
    {
        EXPECT_THROW(
            Config::Load("nonexistent.json"),
            std::runtime_error
        );
    }

    TEST(ConfigTests, LoadConfig_DefaultValues)
    {
        Config config = Config::Default();

        EXPECT_EQ(config.max_file_size, 1024U);
        EXPECT_EQ(config.batch_size, 5U);
        EXPECT_EQ(config.threads_per_block, 32U);
        EXPECT_EQ(config.test_data_dir, "test_data");
        EXPECT_EQ(config.output_dir, "output");
    }

} // namespace ParallelNotary