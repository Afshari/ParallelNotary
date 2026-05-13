#pragma once
#include "FileTask.h"
#include "ThreadSafeQueue.h"

class VerifyWriterThread
{
public:
    VerifyWriterThread(
        ThreadSafeQueue<std::vector<FileTask>>& input_queue
    );

    void run();

private:
    ThreadSafeQueue<std::vector<FileTask>>& m_input_queue;
};