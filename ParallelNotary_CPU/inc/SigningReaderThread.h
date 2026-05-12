#pragma once
#include <vector>
#include <string>
#include "FileTask.h"
#include "ThreadSafeQueue.h"

class SigningReaderThread
{
public:
    SigningReaderThread(
        std::vector<std::string> filepaths,
        ThreadSafeQueue<std::vector<FileTask>>& output_queue
    );

    void run();

private:
    std::vector<std::string> m_filepaths;
    ThreadSafeQueue<std::vector<FileTask>>& m_output_queue;
};