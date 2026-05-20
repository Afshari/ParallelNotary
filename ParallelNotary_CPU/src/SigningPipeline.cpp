#include "SigningPipeline.h"
#include <thread>

SigningPipeline::SigningPipeline(const std::vector<std::string>& filepaths)
    : m_filepaths(filepaths)
{
}

void SigningPipeline::Run()
{
    // Create all thread objects
    SigningReaderThread      reader(m_filepaths, m_reader_queue);
    KGeneratorThread  kgen(m_reader_queue, m_kgen_queue);
    HasherSignerThread signer(m_kgen_queue, m_signer_queue);
    SigningWriterThread      writer(m_signer_queue);

    // Launch all four threads in parallel
    std::jthread t_reader([&reader] { reader.run(); });
    std::jthread t_kgen([&kgen] { kgen.run();   });
    std::jthread t_signer([&signer] { signer.run(); });
    std::jthread t_writer([&writer] { writer.run(); });

    // std::jthread automatically joins on destruction
    // so Run() blocks here until all four threads finish
}