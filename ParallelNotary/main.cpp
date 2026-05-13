#include <iostream>
#include <filesystem>
#include <vector>
#include <string>
#include "Config.h"
#include "Keys.h"
#include "Notary.h"
#include "SigningPipeline.h"
#include "VerifyPipeline.h"

namespace fs = std::filesystem;

int main(int argc, char* argv[])
{
    // Step 1: Determine config directory and mode
    // Usage: ParallelNotary.exe [config_dir] [--verify]
    bool verify_mode = false;
    fs::path config_dir = fs::current_path();

    for (int i = 1; i < argc; i++)
    {
        if (std::string(argv[i]) == "--verify")
            verify_mode = true;
        else
            config_dir = fs::path(argv[i]);
    }

    fs::path config_path = config_dir / "config.json";
    fs::path keys_path = config_dir / "keys.json";

    std::cout << "[INFO] Loading config from: " << config_path << std::endl;
    std::cout << "[INFO] Mode: " << (verify_mode ? "VERIFY" : "SIGN") << std::endl;

    // Step 2: Load config and keys
    try
    {
        Config config = Config::Load(config_path.string());
        Notary::SetConfig(config);
        Keys::Load(keys_path.string());
    }
    catch (const std::exception& e)
    {
        std::cerr << "[ERROR] Failed to load config or keys: " << e.what() << std::endl;
        return 1;
    }

    const auto& config = Notary::GetConfig();

    if (verify_mode)
    {
        // Step 3a: Scan output directory for .signed files
        std::string signed_dir = config.output_dir;

        if (!fs::exists(signed_dir))
        {
            std::cerr << "[ERROR] Signed files directory not found: " << signed_dir << std::endl;
            return 1;
        }

        std::vector<std::string> signed_paths;
        for (const auto& entry : fs::directory_iterator(signed_dir))
        {
            if (entry.is_regular_file() &&
                entry.path().extension() == ".signed")
                signed_paths.push_back(entry.path().string());
        }

        if (signed_paths.empty())
        {
            std::cout << "[INFO] No .signed files found in: " << signed_dir << std::endl;
            return 0;
        }

        std::cout << "[INFO] Found " << signed_paths.size()
            << " files to verify." << std::endl;

        // Step 4a: Run verify pipeline
        try
        {
            VerifyPipeline pipeline(signed_paths);
            pipeline.Run();
        }
        catch (const std::exception& e)
        {
            std::cerr << "[ERROR] Pipeline failed: " << e.what() << std::endl;
            return 1;
        }

        std::cout << "[INFO] Done. Report written to: "
            << config.output_dir << "/report.csv" << std::endl;
    }
    else
    {
        // Step 3b: Scan input directory for plain files
        std::string input_dir = config.input_dir;

        if (!fs::exists(input_dir))
        {
            std::cerr << "[ERROR] Input directory not found: " << input_dir << std::endl;
            return 1;
        }

        std::vector<std::string> filepaths;
        for (const auto& entry : fs::directory_iterator(input_dir))
        {
            if (entry.is_regular_file())
                filepaths.push_back(entry.path().string());
        }

        if (filepaths.empty())
        {
            std::cout << "[INFO] No files found in: " << input_dir << std::endl;
            return 0;
        }

        std::cout << "[INFO] Found " << filepaths.size()
            << " files to sign." << std::endl;

        // Step 4b: Run signing pipeline
        try
        {
            SigningPipeline pipeline(filepaths);
            pipeline.Run();
        }
        catch (const std::exception& e)
        {
            std::cerr << "[ERROR] Pipeline failed: " << e.what() << std::endl;
            return 1;
        }

        std::cout << "[INFO] Done. Signed files written to: "
            << config.output_dir << std::endl;
    }

    return 0;
}