#include "HasherSignerThread.h"
#include "Notary.h"

HasherSignerThread::HasherSignerThread(
    ThreadSafeQueue<std::vector<FileTask>>& input_queue,
    ThreadSafeQueue<std::vector<FileTask>>& output_queue,
    uint64_t* h_privkey,
    uint64_t* h_k
)
    : m_input_queue(input_queue)
    , m_output_queue(output_queue)
    , m_h_privkey(h_privkey)
    , m_h_k(h_k)
{
}

void HasherSignerThread::run()
{
    while (true)
    {
        auto batch = m_input_queue.pop();

        // nullopt means queue is closed and empty — we are done
        if (!batch.has_value())
            break;

        // Filter out tasks that already have errors from the reader
        std::vector<std::string> filepaths;
        std::vector<int> valid_indices;

        for (int i = 0; i < (int)batch->size(); i++)
        {
            if (batch->at(i).status == FileTaskStatus::Pending)
            {
                filepaths.push_back(batch->at(i).filepath);
                valid_indices.push_back(i);
            }
        }

        if (!filepaths.empty())
        {
            // Call Notary::SignBatch — reads files, hashes and signs on GPU
            auto signed_tasks = Notary::SignBatch(filepaths, m_h_privkey, m_h_k);

            // Merge results back into the batch
            for (int i = 0; i < (int)signed_tasks.size(); i++)
            {
                batch->at(valid_indices[i]) = std::move(signed_tasks[i]);
            }
        }

        m_output_queue.push(std::move(*batch));
    }

    // Signal no more data to the writer
    m_output_queue.close();
}