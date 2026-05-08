#include <cuda_runtime.h>
#include <gmp.h>
#include <cgbn/cgbn.h>

// 4 threads per CGBN instance, 256-bit numbers
static const int TPI = 4;
typedef cgbn_context_t<TPI>          context_t;
typedef cgbn_env_t<context_t, 256>   env256_t;

// Kernel: r = a + b (no modular reduction, just raw 256-bit add)
__global__ void kernel_Add256(
    cgbn_mem_t<256>* r,
    cgbn_mem_t<256>* a,
    cgbn_mem_t<256>* b)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t A, B, R;

    cgbn_load(env, A, a);
    cgbn_load(env, B, b);
    cgbn_add(env, R, A, B);
    cgbn_store(env, r, R);
}

// CPU-callable wrapper (this is what the test project calls)
void CGBN_Add256_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b)
{
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_a;
    cgbn_mem_t<256>* d_b;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_a, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_b, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_a, h_a, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_b, h_b, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    // 1 CGBN instance = 1 block, TPI=4 threads
    kernel_Add256 << <1, TPI >> > (d_r, d_a, d_b);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_a);
    cudaFree(d_b);
}