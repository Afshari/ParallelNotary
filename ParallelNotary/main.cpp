
#include <iostream>
#include <filesystem>
#include <vector>
#include <string>
#include "Config.h"
#include "Keys.h"
#include "Notary.h"
#include "SigningPipeline.h"

namespace fs = std::filesystem;

int main(int argc, char* argv[])
{
    // Step 1: Determine config directory
    // Default: current working directory
    // Optional: pass a directory as argument
    fs::path config_dir = (argc > 1) ? fs::path(argv[1]) : fs::current_path();

    fs::path config_path = config_dir / "config.json";
    fs::path keys_path = config_dir / "keys.json";

    std::cout << "[INFO] Loading config from: " << config_path << std::endl;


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

    // Step 3: Scan input directory for files
    const auto& config = Notary::GetConfig();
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

    std::cout << "[INFO] Found " << filepaths.size() << " files to sign." << std::endl;

    // Step 4: Run pipeline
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

    std::cout << "[INFO] Done. Signed files written to: " << config.output_dir << std::endl;

    return 0;
}