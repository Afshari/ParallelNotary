#include "ReaderThread.h"
#include "FileIO.h"

ReaderThread::ReaderThread(
    std::vector<std::string> filepaths,
    int batch_size,
    uint64_t max_file_size,
    ThreadSafeQueue<std::vector<FileTask>>& output_queue
)
    : m_filepaths(std::move(filepaths))
    , m_batch_size(batch_size)
    , m_max_file_size(max_file_size)
    , m_output_queue(output_queue)
{
}

void ReaderThread::run()
{
    std::vector<FileTask> batch;
    batch.reserve(m_batch_size);

    for (const auto& filepath : m_filepaths)
    {
        FileTask task;
        task.filepath = filepath;
        task.data = FileIO::ReadFile(filepath, m_max_file_size);

        if (task.data.empty())
        {
            task.status = FileTaskStatus::FileReadError;
        }

        batch.push_back(std::move(task));

        if ((int)batch.size() == m_batch_size)
        {
            m_output_queue.push(std::move(batch));
            batch.clear();
            batch.reserve(m_batch_size);
        }
    }

    // Push any remaining files as the last batch
    if (!batch.empty())
    {
        m_output_queue.push(std::move(batch));
    }

    // Signal no more data
    m_output_queue.close();
}