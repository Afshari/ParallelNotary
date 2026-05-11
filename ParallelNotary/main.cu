
#include "cuda_runtime.h"
#include "device_launch_parameters.h"

#include <stdio.h>
#include "cpu\GPUMath.h"
#include "FileIO.h"

int main()
{

    std::vector<uint8_t> data = FileIO::ReadFile("test_data/hash/test_invoice.bin");
    return 0;
}

