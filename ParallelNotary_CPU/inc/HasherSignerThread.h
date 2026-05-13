#pragma once
#include <vector>
#include "FileTask.h"
#include "ThreadSafeQueue.h"

class HasherSignerThread
{
public:
    HasherSignerThread(
        ThreadSafeQueue<std::vector<FileTask>>& input_queue,
        ThreadSafeQueue<std::vector<FileTask>>& output_queue
    );

    void run();

private:
    ThreadSafeQueue<std::vector<FileTask>>& m_input_queue;
    ThreadSafeQueue<std::vector<FileTask>>& m_output_queue;
};