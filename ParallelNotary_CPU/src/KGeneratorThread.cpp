#include "KGeneratorThread.h"

KGeneratorThread::KGeneratorThread(
    ThreadSafeQueue<std::vector<FileTask>>& input_queue,
    ThreadSafeQueue<std::vector<FileTask>>& output_queue
)
    : m_input_queue(input_queue)
    , m_output_queue(output_queue)
{
}

void KGeneratorThread::run()
{
    // Seed once per thread lifetime
    std::mt19937_64 rng(std::random_device{}());
    std::uniform_int_distribution<uint64_t> dist(
        std::numeric_limits<uint64_t>::min(),
        std::numeric_limits<uint64_t>::max()
    );

    while (true)
    {
        auto batch = m_input_queue.pop();

        if (!batch.has_value())
            break;

        for (auto& task : *batch)
        {
            // Only generate k for tasks that are still pending
            if (task.status != FileTaskStatus::Pending)
                continue;

            // Generate 4 random uint64_t values for k
            for (int i = 0; i < 4; i++)
                task.k[i] = dist(rng);
        }

        m_output_queue.push(std::move(*batch));
    }

    m_output_queue.close();
}