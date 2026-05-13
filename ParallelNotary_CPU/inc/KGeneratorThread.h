#pragma once
#include <vector>
#include <random>
#include "FileTask.h"
#include "ThreadSafeQueue.h"

class KGeneratorThread
{
public:
    KGeneratorThread(
        ThreadSafeQueue<std::vector<FileTask>>& input_queue,
        ThreadSafeQueue<std::vector<FileTask>>& output_queue
    );

    void run();

private:
    ThreadSafeQueue<std::vector<FileTask>>& m_input_queue;
    ThreadSafeQueue<std::vector<FileTask>>& m_output_queue;

    void GenerateK(uint64_t* k);
};