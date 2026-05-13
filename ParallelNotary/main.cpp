#include "CLParser.h"
#include "AppRunner.h"
#include "Notary.h"
#include <iostream>

int main(int argc, char* argv[])
{
    CLParser args = CLParser::Parse(argc, argv);

    std::cout << "[INFO] Config dir: " << args.GetConfigDir() << std::endl;
    std::cout << "[INFO] Mode: " << (args.IsVerifyMode() ? "VERIFY" : "SIGN") << std::endl;

    try
    {
        Config config = CLParser::LoadConfig(args.GetConfigDir());
        Notary::SetConfig(config);
    }
    catch (const std::exception& e)
    {
        std::cerr << "[ERROR] " << e.what() << std::endl;
        return 1;
    }

    try
    {
        return args.IsVerifyMode()
            ? AppRunner::RunVerify(Notary::GetConfig())
            : AppRunner::RunSign(Notary::GetConfig());
    }
    catch (const std::exception& e)
    {
        std::cerr << "[ERROR] Pipeline failed: " << e.what() << std::endl;
        return 1;
    }
}