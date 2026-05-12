#include "SigningReaderThread.h"
#include "FileIO.h"
#include "Notary.h"

SigningReaderThread::SigningReaderThread(
    std::vector<std::string> filepaths,
    ThreadSafeQueue<std::vector<FileTask>>& output_queue
)
    : m_filepaths(std::move(filepaths))
    , m_output_queue(output_queue)
{
}

void SigningReaderThread::run()
{
    const auto& config = Notary::GetConfig();
    int batch_size = config.batch_size;
    uint64_t max_file_size = config.max_file_size;

    std::vector<FileTask> batch;
    batch.reserve(batch_size);

    for (const auto& filepath : m_filepaths)
    {
        FileTask task;
        task.filepath = filepath;
        task.data = FileIO::ReadFile(filepath, max_file_size);

        if (task.data.empty())
            task.status = FileTaskStatus::FileReadError;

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