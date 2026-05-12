#pragma once
#include <vector>
#include <string>
#include "FileTask.h"
#include "ThreadSafeQueue.h"

class VerifyPipeline
{
public:
    VerifyPipeline(const std::vector<std::string>& filepaths);

    void Run();

private:
    std::vector<std::string> m_filepaths;

    ThreadSafeQueue<std::vector<FileTask>> m_reader_queue;
    ThreadSafeQueue<std::vector<FileTask>> m_verifier_queue;
};