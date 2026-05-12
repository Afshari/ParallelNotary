#pragma once
#include <vector>
#include <string>
#include "FileTask.h"
#include "ThreadSafeQueue.h"

class ReaderThread
{
public:
    ReaderThread(
        const std::vector<std::string> filepaths,
        int batch_size,
        uint64_t max_file_size,
        ThreadSafeQueue<std::vector<FileTask>>& output_queue
    );

    void run();

private:
    const std::vector<std::string>   m_filepaths;
    int                              m_batch_size;
    uint64_t                         m_max_file_size;
    ThreadSafeQueue<std::vector<FileTask>>& m_output_queue;
};