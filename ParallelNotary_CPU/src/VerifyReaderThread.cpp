#include "VerifyReaderThread.h"
#include "FileIO.h"
#include "Notary.h"
#include <cstring>

VerifyReaderThread::VerifyReaderThread(
    std::vector<std::string> filepaths,
    ThreadSafeQueue<std::vector<FileTask>>& output_queue
)
    : m_filepaths(std::move(filepaths))
    , m_output_queue(output_queue)
{
}

void VerifyReaderThread::run()
{
    const auto& config = Notary::GetConfig();
    int batch_size = config.batch_size;

    std::vector<FileTask> batch;
    batch.reserve(batch_size);

    for (const auto& filepath : m_filepaths)
    {
        FileTask task;
        task.filepath = filepath;

        constexpr uint64_t SIGNED_FILE_MAX = 64 + 1024;
        auto raw = FileIO::ReadFile(filepath, SIGNED_FILE_MAX);

        if (raw.size() < 64)
        {
            task.status = FileTaskStatus::FileReadError;
        }
        else
        {
            std::memcpy(task.r, raw.data(), 32);
            std::memcpy(task.s, raw.data() + 32, 32);
            task.data.assign(raw.begin() + 64, raw.end());

            // Mark as Success so VerifyBatch picks it up
            task.status = FileTaskStatus::Success;
        }

        batch.push_back(std::move(task));

        if ((int)batch.size() == batch_size)
        {
            m_output_queue.push(std::move(batch));
            batch.clear();
            batch.reserve(batch_size);
        }
    }

    if (!batch.empty())
        m_output_queue.push(std::move(batch));

    m_output_queue.close();
}