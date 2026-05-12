#pragma once
#include <vector>
#include "FileTask.h"
#include "ThreadSafeQueue.h"

class SigningWriterThread
{
public:
    SigningWriterThread(
        ThreadSafeQueue<std::vector<FileTask>>& input_queue
    );

    void run();

private:
    ThreadSafeQueue<std::vector<FileTask>>& m_input_queue;
};