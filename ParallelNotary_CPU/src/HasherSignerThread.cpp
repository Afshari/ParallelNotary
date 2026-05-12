#include "HasherSignerThread.h"
#include "Notary.h"
#include "Keys.h"

HasherSignerThread::HasherSignerThread(
    ThreadSafeQueue<std::vector<FileTask>>& input_queue,
    ThreadSafeQueue<std::vector<FileTask>>& output_queue
)
    : m_input_queue(input_queue)
    , m_output_queue(output_queue)
{
}

void HasherSignerThread::run()
{
    while (true)
    {
        auto batch = m_input_queue.pop();

        if (!batch.has_value())
            break;

        Notary::SignBatch(*batch, Keys::GetPrivateKey());

        m_output_queue.push(std::move(*batch));
    }

    m_output_queue.close();
}