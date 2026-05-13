#pragma once
#include <vector>
#include "Config.h"

class AppRunner
{
public:
    static int RunSign(const Config& config);
    static int RunVerify(const Config& config);

private:
    static std::vector<std::string> ScanFiles(const std::string& dir,
        const std::string& extension = "");
};