#include "AppRunner.h"
#include "SigningPipeline.h"
#include "VerifyPipeline.h"
#include <filesystem>
#include <iostream>
#include <vector>
#include <string>

namespace fs = std::filesystem;

std::vector<std::string> AppRunner::ScanFiles(const std::string& dir,
    const std::string& extension)
{
    std::vector<std::string> paths;
    for (const auto& entry : fs::directory_iterator(dir))
    {
        if (!entry.is_regular_file()) continue;
        if (!extension.empty() && entry.path().extension() != extension) continue;
        paths.push_back(entry.path().string());
    }
    return paths;
}

int AppRunner::RunSign(const Config& config)
{
    if (!fs::exists(config.input_dir))
    {
        std::cerr << "[ERROR] Input directory not found: " << config.input_dir << std::endl;
        return 1;
    }

    auto filepaths = ScanFiles(config.input_dir);
    if (filepaths.empty())
    {
        std::cout << "[INFO] No files found in: " << config.input_dir << std::endl;
        return 0;
    }

    std::cout << "[INFO] Found " << filepaths.size() << " files to sign." << std::endl;

    SigningPipeline pipeline(filepaths);
    pipeline.Run();

    std::cout << "[INFO] Done. Signed files written to: " << config.output_dir << std::endl;
    return 0;
}

int AppRunner::RunVerify(const Config& config)
{
    if (!fs::exists(config.output_dir))
    {
        std::cerr << "[ERROR] Signed files directory not found: " << config.output_dir << std::endl;
        return 1;
    }

    auto signed_paths = ScanFiles(config.output_dir, ".signed");
    if (signed_paths.empty())
    {
        std::cout << "[INFO] No .signed files found in: " << config.output_dir << std::endl;
        return 0;
    }

    std::cout << "[INFO] Found " << signed_paths.size() << " files to verify." << std::endl;

    VerifyPipeline pipeline(signed_paths);
    pipeline.Run();

    std::cout << "[INFO] Done. Report written to: "
        << config.output_dir << "/report.csv" << std::endl;
    return 0;
}