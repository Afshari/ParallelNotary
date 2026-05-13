#pragma once
#include <filesystem>
#include <string>
#include "Config.h"

namespace fs = std::filesystem;

class CLParser
{
public:
    static CLParser     Parse(int argc, char* argv[]);
    static Config       LoadConfig(const fs::path& config_dir);
    static fs::path     ResolveDir(const std::string& dir, const fs::path& config_dir);

    bool                IsVerifyMode() const { return m_verify_mode; }
    fs::path            GetConfigDir() const { return m_config_dir; }

private:
    CLParser(bool verify_mode, fs::path config_dir)
        : m_verify_mode(verify_mode)
        , m_config_dir(std::move(config_dir))
    {
    }

    bool        m_verify_mode;
    fs::path    m_config_dir;
};