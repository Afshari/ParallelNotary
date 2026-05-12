#pragma once
#include <vector>
#include "FileTask.h"
#include "ThreadSafeQueue.h"

class WriterThread
{
public:
    WriterThread(
        ThreadSafeQueue<std::vector<FileTask>>& input_queue
    );

    void run();

private:
    ThreadSafeQueue<std::vector<FileTask>>& m_input_queue;
};