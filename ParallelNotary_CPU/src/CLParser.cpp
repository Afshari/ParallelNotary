#include "CLParser.h"
#include "Notary.h"
#include "Keys.h"
#include <stdexcept>

CLParser CLParser::Parse(int argc, char* argv[])
{
    bool verify_mode = false;
    fs::path config_dir = fs::current_path();

    for (int i = 1; i < argc; i++)
    {
        std::string arg = argv[i];
        if (arg == "--verify")
            verify_mode = true;
        else
            config_dir = fs::path(arg);
    }

    return CLParser(verify_mode, config_dir);
}

Config CLParser::LoadConfig(const fs::path& config_dir)
{
    fs::path config_path = config_dir / "config.json";
    fs::path keys_path = config_dir / "keys.json";

    if (!fs::exists(config_path))
        throw std::runtime_error("config.json not found in: " + config_dir.string());

    if (!fs::exists(keys_path))
        throw std::runtime_error("keys.json not found in: " + config_dir.string());

    Config config = Config::Load(config_path.string());

    // Resolve input_dir and output_dir relative to config_dir
    config.input_dir = ResolveDir(config.input_dir, config_dir).string();
    config.output_dir = ResolveDir(config.output_dir, config_dir).string();

    Keys::Load(keys_path.string());

    return config;
}

fs::path CLParser::ResolveDir(const std::string& dir, const fs::path& config_dir)
{
    fs::path p(dir);

    // If already absolute, return as-is
    if (p.is_absolute())
        return p;

    // Otherwise resolve relative to config_dir
    return fs::weakly_canonical(config_dir / p);
}