
#include "cuda_runtime.h"
#include "device_launch_parameters.h"

#include <stdio.h>
#include <iostream>
#include "cpu\GPUMath.h"
#include "FileIO.h"
#include "Config.h"
#include "Notary.h"

int main() {

    // Load config from JSON file
    try
    {
        Config config = Config::Load("config.json");
        Notary::SetConfig(config);
    }
    catch (const std::runtime_error& e)
    {
        std::cerr << "Failed to load config: " << e.what() << "\n";
        std::cerr << "Using default config.\n";
        // s_config is already initialized to Default(), so safe to continue
    }


    // std::vector<uint8_t> data = FileIO::ReadFile("test_data/hash/test_invoice.bin");
    return 0;
}

