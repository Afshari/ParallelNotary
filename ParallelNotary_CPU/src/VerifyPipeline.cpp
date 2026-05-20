#include "VerifyPipeline.h"
#include "VerifyReaderThread.h"
#include "HasherVerifierThread.h"
#include "VerifyWriterThread.h"
#include <thread>

VerifyPipeline::VerifyPipeline(const std::vector<std::string>& filepaths)
    : m_filepaths(filepaths)
{
}

void VerifyPipeline::Run()
{
    // Create all thread objects
    VerifyReaderThread    reader(m_filepaths, m_reader_queue);
    HasherVerifierThread  verifier(m_reader_queue, m_verifier_queue);
    VerifyWriterThread    writer(m_verifier_queue);

    // Launch all three threads in parallel
    std::jthread t_reader([&reader] { reader.run();   });
    std::jthread t_verifier([&verifier] { verifier.run(); });
    std::jthread t_writer([&writer] { writer.run();   });

    // std::jthread automatically joins on destruction
    // so Run() blocks here until all three threads finish
}