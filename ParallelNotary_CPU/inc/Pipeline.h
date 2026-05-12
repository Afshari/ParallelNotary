#pragma once
#include <vector>
#include <string>
#include <thread>
#include "ThreadSafeQueue.h"
#include "FileTask.h"
#include "ReaderThread.h"
#include "KGeneratorThread.h"
#include "HasherSignerThread.h"
#include "WriterThread.h"

class Pipeline
{
public:
    Pipeline(const std::vector<std::string>& filepaths);

    void Run();

private:
    std::vector<std::string> m_filepaths;

    ThreadSafeQueue<std::vector<FileTask>> m_reader_queue;
    ThreadSafeQueue<std::vector<FileTask>> m_kgen_queue;
    ThreadSafeQueue<std::vector<FileTask>> m_signer_queue;
};