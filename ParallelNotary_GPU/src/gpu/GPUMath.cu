#include "gpu/GPUMath.cuh"


// Wrapper for r = a * b
__global__ void ModMultWrapper(uint64_t* r, uint64_t* a, uint64_t* b)
{
    _ModMult(r, a, b);
}

// Wrapper for r = a * a (squaring)
__global__ void ModMultSquareWrapper(uint64_t* r, uint64_t* a)
{
    _ModMult(r, a);
}

void ModMultWrapper_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b)
{
    uint64_t* d_r, * d_a, * d_b;

    cudaMalloc(&d_r, 4 * sizeof(uint64_t));
    cudaMalloc(&d_a, 4 * sizeof(uint64_t));
    cudaMalloc(&d_b, 4 * sizeof(uint64_t));

    cudaMemcpy(d_a, h_a, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    cudaMemcpy(d_b, h_b, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);

    ModMultWrapper << <1, 1 >> > (d_r, d_a, d_b);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_a);
    cudaFree(d_b);
}
