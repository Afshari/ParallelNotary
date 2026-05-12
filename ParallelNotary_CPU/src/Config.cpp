#include "Config.h"
#include <boost/json.hpp>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace json = boost::json;

Config Config::Load(const std::string& filepath)
{
    std::ifstream file(filepath);
    if (!file.is_open())
        throw std::runtime_error("Config file not found: " + filepath);

    std::stringstream buffer;
    buffer << file.rdbuf();

    json::value root = json::parse(buffer.str());

    Config config;
    config.max_file_size = root.at("file").at("max_file_size").as_int64();
    config.batch_size = root.at("batch").at("batch_size").as_int64();
    config.threads_per_block = root.at("gpu").at("threads_per_block").as_int64();
    config.test_data_dir = root.at("paths").at("test_data_dir").as_string().c_str();
    config.output_dir = root.at("paths").at("output_dir").as_string().c_str();
    config.input_dir = root.at("paths").at("input_dir").as_string().c_str();

    return config;
}

Config Config::Default()
{
    Config config;
    config.max_file_size = 1024;
    config.batch_size = 5;
    config.threads_per_block = 32;
    config.test_data_dir = "test_data";
    config.output_dir = "output";
    config.input_dir = "input";
    return config;
}