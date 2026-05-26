#pragma once
#include <string>
#include <filesystem>
#include <fstream>
#include "SigningReaderThread.h"
#include "KGeneratorThread.h"
#include "HasherSignerThread.h"
#include "ThreadSafeQueue.h"
#include "FileTask.h"

namespace ParallelNotary {

    namespace fs = std::filesystem;

    static std::string GetTestDataPath(const std::string& relative_path)
    {
        std::string root = fs::current_path()
            .parent_path()
            .parent_path()
            .string();
        return root + "/ParallelNotary_Tests/test_data/" + relative_path;
    }

    // Helper 
    // creates a temp file with given content, returns its path
    static std::string CreateTempFile(const fs::path& dir, const std::string& filename, const std::string& content)
    {
        fs::path filepath = dir / filename;
        std::ofstream f(filepath, std::ios::binary);
        f << content;
        f.close();
        return filepath.string();
    }

    static void RunPipeline(
        const std::vector<std::string>& paths,
        ThreadSafeQueue<std::vector<FileTask>>& input_queue,
        ThreadSafeQueue<std::vector<FileTask>>& kgen_queue,
        ThreadSafeQueue<std::vector<FileTask>>& output_queue)
    {
        SigningReaderThread reader(paths, input_queue);
        reader.run();

        KGeneratorThread kgen(input_queue, kgen_queue);
        kgen.run();

        HasherSignerThread signer(kgen_queue, output_queue);
        signer.run();
    }


} // namespace ParallelNotary