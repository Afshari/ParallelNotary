#include "WriterThread.h"
#include "FileIO.h"
#include "Notary.h"
#include <filesystem>

namespace fs = std::filesystem;

WriterThread::WriterThread(
    ThreadSafeQueue<std::vector<FileTask>>& input_queue
)
    : m_input_queue(input_queue)
{
}

void WriterThread::run()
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

            bool ok = FileIO::WriteFile(output_path, task.data);
            if (!ok)
                task.status = FileTaskStatus::FileReadError;
        }
    }
}