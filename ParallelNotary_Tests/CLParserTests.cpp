#include "pch.h"
#include <filesystem>
#include <fstream>
#include "CLParser.h"
#include "Notary.h"

namespace ParallelNotary {

    namespace fs = std::filesystem;

    class CLParserTest : public ::testing::Test
    {
    protected:
        fs::path temp_dir;

        void SetUp() override
        {
            temp_dir = fs::temp_directory_path() / "CLParserTests";
            fs::create_directories(temp_dir);
        }

        void TearDown() override
        {
            fs::remove_all(temp_dir);
        }

        // Creates a minimal valid config.json
        void CreateConfig(const std::string& input_dir, const std::string& output_dir)
        {
            std::ofstream f(temp_dir / "config.json");
            f << "{\n"
                << "  \"input_dir\": \"" << input_dir << "\",\n"
                << "  \"output_dir\": \"" << output_dir << "\",\n"
                << "  \"max_file_size\": 1024,\n"
                << "  \"batch_size\": 10,\n"
                << "  \"threads_per_block\": 32\n"
                << "}\n";
        }

        // Creates a minimal valid keys.json
        void CreateKeys()
        {
            std::ofstream f(temp_dir / "keys.json");
            f << "{ \"private_key\": \"0102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f20\" }";
        }
    };

    // Test 1: No args 
    // defaults to current path, sign mode
    TEST_F(CLParserTest, NoArgs_DefaultsToCurrentPathAndSignMode)
    {
        char* argv[] = { (char*)"ParallelNotary.exe" };
        auto parser = CLParser::Parse(1, argv);

        EXPECT_FALSE(parser.IsVerifyMode());
        EXPECT_EQ(parser.GetConfigDir(), fs::current_path());
    }

    // Test 2: --verify flag sets verify mode
    TEST_F(CLParserTest, VerifyFlag_SetsVerifyMode)
    {
        char* argv[] = { (char*)"ParallelNotary.exe", (char*)"--verify" };
        auto parser = CLParser::Parse(2, argv);

        EXPECT_TRUE(parser.IsVerifyMode());
    }

    // Test 3: Config dir arg is parsed correctly
    TEST_F(CLParserTest, ConfigDirArg_ParsedCorrectly)
    {
        std::string dir = temp_dir.string();
        char* argv[] = { (char*)"ParallelNotary.exe", (char*)dir.c_str() };
        auto parser = CLParser::Parse(2, argv);

        EXPECT_FALSE(parser.IsVerifyMode());
        EXPECT_EQ(parser.GetConfigDir(), fs::path(dir));
    }

    // Test 4: Both config dir and --verify parsed correctly
    TEST_F(CLParserTest, ConfigDirAndVerifyFlag_BothParsedCorrectly)
    {
        std::string dir = temp_dir.string();
        char* argv[] = { (char*)"ParallelNotary.exe", (char*)dir.c_str(), (char*)"--verify" };
        auto parser = CLParser::Parse(3, argv);

        EXPECT_TRUE(parser.IsVerifyMode());
        EXPECT_EQ(parser.GetConfigDir(), fs::path(dir));
    }

    // Test 5: --verify before config dir 
    // order doesn't matter
    TEST_F(CLParserTest, VerifyFlagBeforeConfigDir_OrderDoesNotMatter)
    {
        std::string dir = temp_dir.string();
        char* argv[] = { (char*)"ParallelNotary.exe", (char*)"--verify", (char*)dir.c_str() };
        auto parser = CLParser::Parse(3, argv);

        EXPECT_TRUE(parser.IsVerifyMode());
        EXPECT_EQ(parser.GetConfigDir(), fs::path(dir));
    }

    // Test 6: Missing config.json throws exception
    TEST_F(CLParserTest, MissingConfigJson_ThrowsException)
    {
        EXPECT_THROW(CLParser::LoadConfig(temp_dir), std::runtime_error);
    }

    // Test 7: Missing keys.json throws exception
    TEST_F(CLParserTest, MissingKeysJson_ThrowsException)
    {
        CreateConfig("input", "output");
        // No keys.json created
        EXPECT_THROW(CLParser::LoadConfig(temp_dir), std::runtime_error);
    }

    // Test 8: Relative input_dir resolved relative to config_dir
    TEST_F(CLParserTest, RelativeInputDir_ResolvedRelativeToConfigDir)
    {
        fs::path resolved = CLParser::ResolveDir("input", temp_dir);
        EXPECT_EQ(resolved, fs::weakly_canonical(temp_dir / "input"));
    }

    // Test 9: Absolute input_dir returned as-is
    TEST_F(CLParserTest, AbsoluteInputDir_ReturnedAsIs)
    {
        fs::path abs = fs::temp_directory_path() / "absolute_input";
        fs::path resolved = CLParser::ResolveDir(abs.string(), temp_dir);
        EXPECT_EQ(resolved, abs);
    }

    // Test 10: ResolveDir handles nested relative paths
    TEST_F(CLParserTest, NestedRelativePath_ResolvedCorrectly)
    {
        fs::path resolved = CLParser::ResolveDir("data/input", temp_dir);
        EXPECT_EQ(resolved, fs::weakly_canonical(temp_dir / "data" / "input"));
    }

} // namespace ParallelNotary