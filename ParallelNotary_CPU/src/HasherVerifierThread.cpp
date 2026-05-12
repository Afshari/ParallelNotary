#include "HasherVerifierThread.h"
#include "Notary.h"

HasherVerifierThread::HasherVerifierThread(
    ThreadSafeQueue<std::vector<FileTask>>& input_queue,
    ThreadSafeQueue<std::vector<FileTask>>& output_queue
)
    : m_input_queue(input_queue)
    , m_output_queue(output_queue)
{
}

void HasherVerifierThread::run()
{
    while (true)
    {
        auto batch = m_input_queue.pop();

        if (!batch.has_value())
            break;

        Notary::VerifyBatch(*batch);

        m_output_queue.push(std::move(*batch));
    }

    m_output_queue.close();
}