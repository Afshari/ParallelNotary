#pragma once
#include <vector>
#include <cstdint>
#include "FileTask.h"
#include "ThreadSafeQueue.h"

class HasherSignerThread
{
public:
    HasherSignerThread(
        ThreadSafeQueue<std::vector<FileTask>>& input_queue,
        ThreadSafeQueue<std::vector<FileTask>>& output_queue,
        uint64_t* h_privkey,
        uint64_t* h_k
    );

    void run();

private:
    ThreadSafeQueue<std::vector<FileTask>>& m_input_queue;
    ThreadSafeQueue<std::vector<FileTask>>& m_output_queue;
    uint64_t* m_h_privkey;
    uint64_t* m_h_k;
};