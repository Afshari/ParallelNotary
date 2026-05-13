#include "VerifyWriterThread.h"
#include "Notary.h"
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

VerifyWriterThread::VerifyWriterThread(
    ThreadSafeQueue<std::vector<FileTask>>& input_queue
)
    : m_input_queue(input_queue)
{
}

void VerifyWriterThread::run()
{
    const auto& config = Notary::GetConfig();
    std::string output_dir = config.output_dir;

    fs::create_directories(output_dir);

    std::string report_path = output_dir + "/report.csv";
    std::ofstream report(report_path);
    report << "filename,status\n";

    while (true)
    {
        auto batch = m_input_queue.pop();

        if (!batch.has_value())
            break;

        for (const auto& task : *batch)
        {
            std::string filename = fs::path(task.filepath).filename().string();
            std::string status = (task.verify_result == 1) ? "pass" : "fail";
            report << filename << "," << status << "\n";
        }
    }
}