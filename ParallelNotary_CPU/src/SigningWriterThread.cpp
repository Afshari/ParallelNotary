#include "SigningWriterThread.h"
#include "FileIO.h"
#include "Notary.h"
#include <filesystem>
#include <cstring>

namespace fs = std::filesystem;

SigningWriterThread::SigningWriterThread(
    ThreadSafeQueue<std::vector<FileTask>>& input_queue
)
    : m_input_queue(input_queue)
{
}

void SigningWriterThread::run()
{
    const auto& config = Notary::GetConfig();
    std::string output_dir = config.output_dir;

    fs::create_directories(output_dir);

    while (true)
    {
        auto batch = m_input_queue.pop();

        if (!batch.has_value())
            break;

        for (auto& task : *batch)
        {
            if (task.status != FileTaskStatus::Success)
                continue;

            std::string filename = fs::path(task.filepath).filename().string();
            std::string output_path = output_dir + "/" + filename + ".signed";

            // Build signed file: [r: 32 bytes][s: 32 bytes][original data]
            std::vector<uint8_t> signed_data;
            signed_data.resize(32 + 32 + task.data.size());

            std::memcpy(signed_data.data(), task.r, 32);
            std::memcpy(signed_data.data() + 32, task.s, 32);
            std::memcpy(signed_data.data() + 64, task.data.data(), task.data.size());

            bool ok = FileIO::WriteFile(output_path, signed_data);
            if (!ok)
                task.status = FileTaskStatus::FileReadError;
        }
    }
}