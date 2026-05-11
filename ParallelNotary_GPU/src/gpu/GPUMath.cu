#include "gpu/GPUMath.cuh"
#include <vector>

// ---------------------------------------------------------------------------------------
// Wrapper for r = a * b mod P
__global__ void ModMultWrapper(cgbn_mem_t<256>* r,
    cgbn_mem_t<256>* a,
    cgbn_mem_t<256>* b)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t A, B, R, P;

    cgbn_load(env, A, a);
    cgbn_load(env, B, b);
    LoadP(env, P);

    _ModMult(env, R, A, B, P);
    cgbn_store(env, r, R);
}

void ModMultWrapper_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b)
{
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_a;
    cgbn_mem_t<256>* d_b;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_a, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_b, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_a, h_a, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_b, h_b, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModMultWrapper << <1, TPI >> > (d_r, d_a, d_b);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_a);
    cudaFree(d_b);
}

// ---------------------------------------------------------------------------------------
// Wrapper for r = r * a mod P  (in-place)
__global__ void ModMultInPlaceWrapper(cgbn_mem_t<256>* r, cgbn_mem_t<256>* a)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t R, A, P;

    cgbn_load(env, R, r);
    cgbn_load(env, A, a);
    LoadP(env, P);

    _ModMult(env, R, A, P);
    cgbn_store(env, r, R);
}

void ModMultInPlaceWrapper_CPU(uint64_t* h_r, uint64_t* h_a)
{
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_a;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_a, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_r, h_r, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_a, h_a, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModMultInPlaceWrapper << <1, TPI >> > (d_r, d_a);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_a);
}

// ---------------------------------------------------------------------------------------
// Wrapper for GPU (global kernel)
__global__ void ModInvWrapper(cgbn_mem_t<256>* R)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t r, P;

    cgbn_load(env, r, R);
    LoadP(env, P);

    _ModInv(env, r, P);

    cgbn_store(env, R, r);
}

// ---------------------------------------------------------------------------------------
// Wrapper for CPU (host function to call from GoogleTest)
void ModInvWrapper_CPU(uint64_t* h_r)
{
    cgbn_mem_t<256>* d_r;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMemcpy(d_r, h_r, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModInvWrapper << <1, TPI >> > (d_r);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
}

// ---------------------------------------------------------------------------------------
__global__ void ModInvNWrapper(cgbn_mem_t<256>* R)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t r, N;

    cgbn_load(env, r, R);
    LoadN(env, N);

    _ModInvN(env, r, N);

    cgbn_store(env, R, r);
}

// ---------------------------------------------------------------------------------------
void ModInvNWrapper_CPU(uint64_t* h_r)
{
    cgbn_mem_t<256>* d_r;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMemcpy(d_r, h_r, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModInvNWrapper << <1, TPI >> > (d_r);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
}


// ---------------------------------------------------------------------------------------
// Wrapper for r = a - b mod P
__global__ void ModSubWrapper(cgbn_mem_t<256>* r,
    cgbn_mem_t<256>* a,
    cgbn_mem_t<256>* b)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t A, B, R, P;

    cgbn_load(env, A, a);
    cgbn_load(env, B, b);
    LoadP(env, P);

    ModSub256(env, R, A, B, P);
    cgbn_store(env, r, R);
}

void ModSubWrapper_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b)
{
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_a;
    cgbn_mem_t<256>* d_b;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_a, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_b, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_a, h_a, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_b, h_b, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModSubWrapper << <1, TPI >> > (d_r, d_a, d_b);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_a);
    cudaFree(d_b);
}

// ---------------------------------------------------------------------------------------
// Wrapper for r = r - b mod P (in-place)
__global__ void ModSubInPlaceWrapper(cgbn_mem_t<256>* r,
    cgbn_mem_t<256>* b)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t R, B, P;

    cgbn_load(env, R, r);
    cgbn_load(env, B, b);
    LoadP(env, P);

    ModSub256(env, R, B, P);
    cgbn_store(env, r, R);
}

void ModSubInPlaceWrapper_CPU(uint64_t* h_r, uint64_t* h_b)
{
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_b;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_b, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_r, h_r, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_b, h_b, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModSubInPlaceWrapper << <1, TPI >> > (d_r, d_b);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_b);
}

// ---------------------------------------------------------------------------------------
__global__ void ModNegWrapper(cgbn_mem_t<256>* r, cgbn_mem_t<256>* a)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t A, R, P;

    cgbn_load(env, A, a);
    LoadP(env, P);

    ModNeg256(env, R, A, P);
    cgbn_store(env, r, R);
}

void ModNegWrapper_CPU(uint64_t* h_r, uint64_t* h_a)
{
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_a;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_a, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_a, h_a, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModNegWrapper << <1, TPI >> > (d_r, d_a);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_a);
}

// ---------------------------------------------------------------------------------------
__global__ void ModNegInPlaceWrapper(cgbn_mem_t<256>* r)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t R, P;

    cgbn_load(env, R, r);
    LoadP(env, P);

    ModNeg256(env, R, P);
    cgbn_store(env, r, R);
}

void ModNegInPlaceWrapper_CPU(uint64_t* h_r)
{
    cgbn_mem_t<256>* d_r;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMemcpy(d_r, h_r, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModNegInPlaceWrapper << <1, TPI >> > (d_r);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
}


// ---------------------------------------------------------------------------------------
__global__ void ModSqrWrapper(cgbn_mem_t<256>* rp, cgbn_mem_t<256>* up)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t UP, RP, P;

    cgbn_load(env, UP, up);
    LoadP(env, P);

    _ModSqr(env, RP, UP, P);
    cgbn_store(env, rp, RP);
}

void ModSqrWrapper_CPU(uint64_t* h_rp, uint64_t* h_up)
{
    cgbn_mem_t<256>* d_rp;
    cgbn_mem_t<256>* d_up;

    cudaMalloc(&d_rp, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_up, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_up, h_up, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModSqrWrapper << <1, TPI >> > (d_rp, d_up);
    cudaDeviceSynchronize();

    cudaMemcpy(h_rp, d_rp, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_rp);
    cudaFree(d_up);
}

// ---------------------------------------------------------------------------------------
__global__ void PointDoubleWrapper(cgbn_mem_t<256>* px, cgbn_mem_t<256>* py)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t PX, PY, P;

    cgbn_load(env, PX, px);
    cgbn_load(env, PY, py);
    LoadP(env, P);

    _PointDouble(env, PX, PY, P);

    cgbn_store(env, px, PX);
    cgbn_store(env, py, PY);
}

void PointDoubleWrapper_CPU(uint64_t* h_px, uint64_t* h_py)
{
    cgbn_mem_t<256>* d_px;
    cgbn_mem_t<256>* d_py;

    cudaMalloc(&d_px, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_py, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_px, h_px, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_py, h_py, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    PointDoubleWrapper << <1, TPI >> > (d_px, d_py);
    cudaDeviceSynchronize();

    cudaMemcpy(h_px, d_px, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);
    cudaMemcpy(h_py, d_py, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_px);
    cudaFree(d_py);
}

// ---------------------------------------------------------------------------------------
__global__ void PointAddWrapper(cgbn_mem_t<256>* px, cgbn_mem_t<256>* py,
    cgbn_mem_t<256>* qx, cgbn_mem_t<256>* qy)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t PX, PY, QX, QY, P;

    cgbn_load(env, PX, px);
    cgbn_load(env, PY, py);
    cgbn_load(env, QX, qx);
    cgbn_load(env, QY, qy);
    LoadP(env, P);

    _PointAdd(env, PX, PY, QX, QY, P);

    cgbn_store(env, px, PX);
    cgbn_store(env, py, PY);
}

void PointAddWrapper_CPU(uint64_t* h_px, uint64_t* h_py,
    uint64_t* h_qx, uint64_t* h_qy)
{
    cgbn_mem_t<256>* d_px;
    cgbn_mem_t<256>* d_py;
    cgbn_mem_t<256>* d_qx;
    cgbn_mem_t<256>* d_qy;

    cudaMalloc(&d_px, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_py, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_qx, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_qy, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_px, h_px, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_py, h_py, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_qx, h_qx, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_qy, h_qy, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    PointAddWrapper << <1, TPI >> > (d_px, d_py, d_qx, d_qy);
    cudaDeviceSynchronize();

    cudaMemcpy(h_px, d_px, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);
    cudaMemcpy(h_py, d_py, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_px);
    cudaFree(d_py);
    cudaFree(d_qx);
    cudaFree(d_qy);
}

// ---------------------------------------------------------------------------------------
__global__ void ComputePublicKeyWrapper(cgbn_mem_t<256>* px,
    cgbn_mem_t<256>* py,
    cgbn_mem_t<256>* privkey)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t PX, PY, PRIVKEY, P;

    cgbn_load(env, PRIVKEY, privkey);
    LoadP(env, P);

    _ComputePublicKey(env, PX, PY, PRIVKEY, P);

    cgbn_store(env, px, PX);
    cgbn_store(env, py, PY);
}

void ComputePublicKeyWrapper_CPU(uint64_t* h_px, uint64_t* h_py, uint64_t* h_privkey)
{
    cgbn_mem_t<256>* d_px;
    cgbn_mem_t<256>* d_py;
    cgbn_mem_t<256>* d_privkey;

    cudaMalloc(&d_px, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_py, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_privkey, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_privkey, h_privkey, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ComputePublicKeyWrapper << <1, TPI >> > (d_px, d_py, d_privkey);
    cudaDeviceSynchronize();

    cudaMemcpy(h_px, d_px, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);
    cudaMemcpy(h_py, d_py, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_px);
    cudaFree(d_py);
    cudaFree(d_privkey);
}


// ---------------------------------------------------------------------------------------
// Wrapper for r = a - b mod N
__global__ void ModSubNWrapper(cgbn_mem_t<256>* r,
    cgbn_mem_t<256>* a,
    cgbn_mem_t<256>* b)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t A, B, R, N;

    cgbn_load(env, A, a);
    cgbn_load(env, B, b);
    LoadN(env, N);

    ModSubN(env, R, A, B, N);
    cgbn_store(env, r, R);
}

void ModSubNWrapper_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b)
{
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_a;
    cgbn_mem_t<256>* d_b;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_a, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_b, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_a, h_a, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_b, h_b, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModSubNWrapper << <1, TPI >> > (d_r, d_a, d_b);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_a);
    cudaFree(d_b);
}

// ---------------------------------------------------------------------------------------
// Wrapper for r = r - b mod N (in-place)
__global__ void ModSubNInPlaceWrapper(cgbn_mem_t<256>* r,
    cgbn_mem_t<256>* b)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t R, B, N;

    cgbn_load(env, R, r);
    cgbn_load(env, B, b);
    LoadN(env, N);

    ModSubN(env, R, B, N);
    cgbn_store(env, r, R);
}

void ModSubNInPlaceWrapper_CPU(uint64_t* h_r, uint64_t* h_b)
{
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_b;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_b, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_r, h_r, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_b, h_b, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModSubNInPlaceWrapper << <1, TPI >> > (d_r, d_b);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_b);
}

// ---------------------------------------------------------------------------------------
__global__ void ModNegNWrapper(cgbn_mem_t<256>* r, cgbn_mem_t<256>* a)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t A, R, N;

    cgbn_load(env, A, a);
    LoadN(env, N);

    ModNegN(env, R, A, N);
    cgbn_store(env, r, R);
}

void ModNegNWrapper_CPU(uint64_t* h_r, uint64_t* h_a)
{
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_a;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_a, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_a, h_a, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModNegNWrapper << <1, TPI >> > (d_r, d_a);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_a);
}

// ---------------------------------------------------------------------------------------
__global__ void ModNegNInPlaceWrapper(cgbn_mem_t<256>* r)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t R, N;

    cgbn_load(env, R, r);
    LoadN(env, N);

    ModNegN(env, R, N);
    cgbn_store(env, r, R);
}

void ModNegNInPlaceWrapper_CPU(uint64_t* h_r)
{
    cgbn_mem_t<256>* d_r;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMemcpy(d_r, h_r, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModNegNInPlaceWrapper << <1, TPI >> > (d_r);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
}

// ---------------------------------------------------------------------------------------
__global__ void ModMultNWrapper(cgbn_mem_t<256>* r,
    cgbn_mem_t<256>* a,
    cgbn_mem_t<256>* b)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t A, B, R, N;

    cgbn_load(env, A, a);
    cgbn_load(env, B, b);
    LoadN(env, N);

    _ModMultN(env, R, A, B, N);
    cgbn_store(env, r, R);
}

// ---------------------------------------------------------------------------------------
void ModMultNWrapper_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b)
{
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_a;
    cgbn_mem_t<256>* d_b;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_a, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_b, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_a, h_a, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_b, h_b, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    ModMultNWrapper << <1, TPI >> > (d_r, d_a, d_b);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_a);
    cudaFree(d_b);
}

// ---------------------------------------------------------------------------------------
// Step 1: r_point = k * G
// Input:  k (the random nonce)
// Output: rx, ry (the point k*G on secp256k1)
// ---------------------------------------------------------------------------------------
__global__ void SignStep1Kernel(cgbn_mem_t<256>* rx,
    cgbn_mem_t<256>* ry,
    cgbn_mem_t<256>* k)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t RX, RY, K, P;

    cgbn_load(env, K, k);
    LoadP(env, P);

    // Reuse _ComputePublicKey since r_point = k * G
    // is the same operation as computing a public key
    _ComputePublicKey(env, RX, RY, K, P);

    cgbn_store(env, rx, RX);
    cgbn_store(env, ry, RY);
}

void SignStep1Wrapper_CPU(uint64_t* h_rx, uint64_t* h_ry, uint64_t* h_k)
{
    cgbn_mem_t<256>* d_rx;
    cgbn_mem_t<256>* d_ry;
    cgbn_mem_t<256>* d_k;

    cudaMalloc(&d_rx, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_ry, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_k, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_k, h_k, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    SignStep1Kernel << <1, TPI >> > (d_rx, d_ry, d_k);
    cudaDeviceSynchronize();

    cudaMemcpy(h_rx, d_rx, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);
    cudaMemcpy(h_ry, d_ry, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_rx);
    cudaFree(d_ry);
    cudaFree(d_k);
}

// ---------------------------------------------------------------------------------------
// Step 2: r = r_point.x mod n
// Input:  rx (x coordinate of r_point)
// Output: r
// ---------------------------------------------------------------------------------------
__global__ void SignStep2Kernel(cgbn_mem_t<256>* r,
    cgbn_mem_t<256>* rx)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t R, RX, N;

    cgbn_load(env, RX, rx);
    LoadN(env, N);

    cgbn_rem(env, R, RX, N);

    cgbn_store(env, r, R);
}

void SignStep2Wrapper_CPU(uint64_t* h_r, uint64_t* h_rx)
{
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_rx;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_rx, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_rx, h_rx, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    SignStep2Kernel << <1, TPI >> > (d_r, d_rx);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_rx);
}

// ---------------------------------------------------------------------------------------
// Step 3: Check if r == 0
// Input:  r
// Output: 1 if r == 0 (must retry with new k), 0 if r != 0 (continue)
// ---------------------------------------------------------------------------------------
__global__ void SignStep3Kernel(uint32_t* result,
    cgbn_mem_t<256>* r)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t R;

    cgbn_load(env, R, r);

    uint32_t is_zero = (cgbn_compare_ui32(env, R, 0) == 0) ? 1 : 0;

    if (threadIdx.x == 0)
        *result = is_zero;
}

void SignStep3Wrapper_CPU(uint32_t* h_result, uint64_t* h_r)
{
    uint32_t* d_result;
    cgbn_mem_t<256>* d_r;

    cudaMalloc(&d_result, sizeof(uint32_t));
    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_r, h_r, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    SignStep3Kernel << <1, TPI >> > (d_result, d_r);
    cudaDeviceSynchronize();

    cudaMemcpy(h_result, d_result, sizeof(uint32_t), cudaMemcpyDeviceToHost);

    cudaFree(d_result);
    cudaFree(d_r);
}

// ---------------------------------------------------------------------------------------
// Step 4: k_inv = inv(k) mod n
// Input:  k (the random nonce)
// Output: k_inv
// ---------------------------------------------------------------------------------------
__global__ void SignStep4Kernel(cgbn_mem_t<256>* k_inv,
    cgbn_mem_t<256>* k)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t K, N;

    cgbn_load(env, K, k);
    LoadN(env, N);

    _ModInvN(env, K, N);

    cgbn_store(env, k_inv, K);
}

void SignStep4Wrapper_CPU(uint64_t* h_k_inv, uint64_t* h_k)
{
    cgbn_mem_t<256>* d_k_inv;
    cgbn_mem_t<256>* d_k;

    cudaMalloc(&d_k_inv, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_k, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_k, h_k, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    SignStep4Kernel << <1, TPI >> > (d_k_inv, d_k);
    cudaDeviceSynchronize();

    cudaMemcpy(h_k_inv, d_k_inv, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_k_inv);
    cudaFree(d_k);
}

// ---------------------------------------------------------------------------------------
// Step 5: tmp = r * privkey mod n
// Input:  r, privkey
// Output: tmp
// ---------------------------------------------------------------------------------------
__global__ void SignStep5Kernel(cgbn_mem_t<256>* tmp,
    cgbn_mem_t<256>* r,
    cgbn_mem_t<256>* privkey)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t R, PRIVKEY, TMP, N;

    cgbn_load(env, R, r);
    cgbn_load(env, PRIVKEY, privkey);
    LoadN(env, N);

    _ModMultN(env, TMP, R, PRIVKEY, N);

    cgbn_store(env, tmp, TMP);
}

void SignStep5Wrapper_CPU(uint64_t* h_tmp,
    uint64_t* h_r,
    uint64_t* h_privkey)
{
    cgbn_mem_t<256>* d_tmp;
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_privkey;

    cudaMalloc(&d_tmp, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_privkey, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_r, h_r, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_privkey, h_privkey, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    SignStep5Kernel << <1, TPI >> > (d_tmp, d_r, d_privkey);
    cudaDeviceSynchronize();

    cudaMemcpy(h_tmp, d_tmp, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_tmp);
    cudaFree(d_r);
    cudaFree(d_privkey);
}

// ---------------------------------------------------------------------------------------
// Step 6: inner = (message + tmp) mod n
// Input:  message, tmp
// Output: inner
// NOTE:   message + tmp can overflow 256 bits — use wide addition
// ---------------------------------------------------------------------------------------
__global__ void SignStep6Kernel(cgbn_mem_t<256>* inner,
    cgbn_mem_t<256>* message,
    cgbn_mem_t<256>* tmp)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t MESSAGE, TMP, INNER, N;

    cgbn_load(env, MESSAGE, message);
    cgbn_load(env, TMP, tmp);
    LoadN(env, N);

    // Use wide addition to handle overflow
    // cgbn_add returns the carry (1 if overflow)
    int32_t carry = cgbn_add(env, INNER, MESSAGE, TMP);

    // If overflow, we need to add carry * 2^256 mod n
    // 2^256 mod n = 2^256 - n (since 2^256 = 1*n + (2^256 - n))
    if (carry) {
        // 2^256 mod n as a cgbn_t
        env256_t::cgbn_t correction;
        // 2^256 mod n = n's complement = subtract n from 0 with borrow handled
        // Actually: 2^256 mod n = 2^256 - n
        // We compute: INNER = INNER + (2^256 mod n)
        // 2^256 mod n = 0x14551231950b75fc4402da1732fc9bebf
        cgbn_set_ui32(env, correction, 0);
        cgbn_insert_bits_ui32(env, correction, correction, 0, 32, 0x2FC9BEBFu);
        cgbn_insert_bits_ui32(env, correction, correction, 32, 32, 0x402DA173u);
        cgbn_insert_bits_ui32(env, correction, correction, 64, 32, 0x50B75FC4u);
        cgbn_insert_bits_ui32(env, correction, correction, 96, 32, 0x45512319u);
        cgbn_insert_bits_ui32(env, correction, correction, 128, 32, 0x00000001u);
        cgbn_add(env, INNER, INNER, correction);
    }

    // Final reduction mod n
    cgbn_rem(env, INNER, INNER, N);

    cgbn_store(env, inner, INNER);
}

void SignStep6Wrapper_CPU(uint64_t* h_inner,
    uint64_t* h_message,
    uint64_t* h_tmp)
{
    cgbn_mem_t<256>* d_inner;
    cgbn_mem_t<256>* d_message;
    cgbn_mem_t<256>* d_tmp;

    cudaMalloc(&d_inner, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_message, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_tmp, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_message, h_message, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_tmp, h_tmp, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    SignStep6Kernel << <1, TPI >> > (d_inner, d_message, d_tmp);
    cudaDeviceSynchronize();

    cudaMemcpy(h_inner, d_inner, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_inner);
    cudaFree(d_message);
    cudaFree(d_tmp);
}

// ---------------------------------------------------------------------------------------
// Step 7: s = k_inv * inner mod n
// Input:  k_inv, inner
// Output: s
// ---------------------------------------------------------------------------------------
__global__ void SignStep7Kernel(cgbn_mem_t<256>* s,
    cgbn_mem_t<256>* k_inv,
    cgbn_mem_t<256>* inner)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t K_INV, INNER, S, N;

    cgbn_load(env, K_INV, k_inv);
    cgbn_load(env, INNER, inner);
    LoadN(env, N);

    _ModMultN(env, S, K_INV, INNER, N);

    cgbn_store(env, s, S);
}

void SignStep7Wrapper_CPU(uint64_t* h_s,
    uint64_t* h_k_inv,
    uint64_t* h_inner)
{
    cgbn_mem_t<256>* d_s;
    cgbn_mem_t<256>* d_k_inv;
    cgbn_mem_t<256>* d_inner;

    cudaMalloc(&d_s, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_k_inv, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_inner, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_k_inv, h_k_inv, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_inner, h_inner, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    SignStep7Kernel << <1, TPI >> > (d_s, d_k_inv, d_inner);
    cudaDeviceSynchronize();

    cudaMemcpy(h_s, d_s, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_s);
    cudaFree(d_k_inv);
    cudaFree(d_inner);
}

// ---------------------------------------------------------------------------------------
__global__ void SignWrapper(cgbn_mem_t<256>* r,
    cgbn_mem_t<256>* s,
    cgbn_mem_t<256>* message,
    cgbn_mem_t<256>* privkey,
    cgbn_mem_t<256>* k)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t R, S, MSG, PRIVKEY, K, P, N;

    cgbn_load(env, MSG, message);
    cgbn_load(env, PRIVKEY, privkey);
    cgbn_load(env, K, k);
    LoadP(env, P);
    LoadN(env, N);

    _Sign(env, R, S, MSG, PRIVKEY, K, P, N);

    cgbn_store(env, r, R);
    cgbn_store(env, s, S);
}

void SignWrapper_CPU(uint64_t* h_r,
    uint64_t* h_s,
    uint64_t* h_message,
    uint64_t* h_privkey,
    uint64_t* h_k)
{
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_s;
    cgbn_mem_t<256>* d_message;
    cgbn_mem_t<256>* d_privkey;
    cgbn_mem_t<256>* d_k;

    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_s, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_message, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_privkey, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_k, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_message, h_message, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_privkey, h_privkey, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_k, h_k, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    SignWrapper << <1, TPI >> > (d_r, d_s, d_message, d_privkey, d_k);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);
    cudaMemcpy(h_s, d_s, sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_s);
    cudaFree(d_message);
    cudaFree(d_privkey);
    cudaFree(d_k);
}


// --------------------------------------------------------------------------------
// SignBatchWrapper - sign multiple messages in parallel
// Each group of TPI threads handles one file
// num_files: total number of files
// --------------------------------------------------------------------------------
__global__ void SignBatchWrapper(
    cgbn_mem_t<256>* r,
    cgbn_mem_t<256>* s,
    cgbn_mem_t<256>* messages,
    cgbn_mem_t<256>* privkey,
    cgbn_mem_t<256>* k,
    uint32_t num_files)
{
    // Each instance handles one file
    uint32_t instance = (blockIdx.x * blockDim.x + threadIdx.x) / TPI;
    if (instance >= num_files)
        return;

    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t R, S, MSG, PRIVKEY, K, P, N;

    cgbn_load(env, MSG, &messages[instance]);
    cgbn_load(env, PRIVKEY, privkey);
    cgbn_load(env, K, k);
    LoadP(env, P);
    LoadN(env, N);

    _Sign(env, R, S, MSG, PRIVKEY, K, P, N);

    cgbn_store(env, &r[instance], R);
    cgbn_store(env, &s[instance], S);
}

// --------------------------------------------------------------------------------
void SignBatchWrapper_CPU(
    uint64_t* h_r,
    uint64_t* h_s,
    uint64_t* h_messages,
    uint64_t* h_privkey,
    uint64_t* h_k,
    uint32_t  num_files)
{
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_s;
    cgbn_mem_t<256>* d_messages;
    cgbn_mem_t<256>* d_privkey;
    cgbn_mem_t<256>* d_k;

    cudaMalloc(&d_r, num_files * sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_s, num_files * sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_messages, num_files * sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_privkey, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_k, sizeof(cgbn_mem_t<256>));

    // Copy messages
    cudaMemcpy(d_messages, h_messages, num_files * sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_privkey, h_privkey, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_k, h_k, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    // Launch: num_files instances, TPI threads each
    int threads_per_block = 32; // must be multiple of TPI
    int total_threads = num_files * TPI;
    int blocks = (total_threads + threads_per_block - 1) / threads_per_block;

    SignBatchWrapper << <blocks, threads_per_block >> > (
        d_r, d_s, d_messages, d_privkey, d_k, num_files);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, num_files * sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);
    cudaMemcpy(h_s, d_s, num_files * sizeof(cgbn_mem_t<256>), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_s);
    cudaFree(d_messages);
    cudaFree(d_privkey);
    cudaFree(d_k);
}

// ---------------------------------------------------------------------------------------
__global__ void VerifyWrapper(uint32_t* result,
    cgbn_mem_t<256>* r,
    cgbn_mem_t<256>* s,
    cgbn_mem_t<256>* message,
    cgbn_mem_t<256>* pubkey_x,
    cgbn_mem_t<256>* pubkey_y)
{
    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t R, S, MSG, PX, PY, P, N;

    cgbn_load(env, R, r);
    cgbn_load(env, S, s);
    cgbn_load(env, MSG, message);
    cgbn_load(env, PX, pubkey_x);
    cgbn_load(env, PY, pubkey_y);
    LoadP(env, P);
    LoadN(env, N);

    uint32_t res = _Verify(env, R, S, MSG, PX, PY, P, N);

    if (threadIdx.x == 0)
        *result = res;
}

void VerifyWrapper_CPU(uint32_t* h_result,
    uint64_t* h_r,
    uint64_t* h_s,
    uint64_t* h_message,
    uint64_t* h_pubkey_x,
    uint64_t* h_pubkey_y)
{
    uint32_t* d_result;
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_s;
    cgbn_mem_t<256>* d_message;
    cgbn_mem_t<256>* d_pubkey_x;
    cgbn_mem_t<256>* d_pubkey_y;

    cudaMalloc(&d_result, sizeof(uint32_t));
    cudaMalloc(&d_r, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_s, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_message, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_pubkey_x, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_pubkey_y, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_r, h_r, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_s, h_s, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_message, h_message, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_pubkey_x, h_pubkey_x, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_pubkey_y, h_pubkey_y, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    VerifyWrapper << <1, TPI >> > (d_result, d_r, d_s, d_message, d_pubkey_x, d_pubkey_y);
    cudaDeviceSynchronize();

    cudaMemcpy(h_result, d_result, sizeof(uint32_t), cudaMemcpyDeviceToHost);

    cudaFree(d_result);
    cudaFree(d_r);
    cudaFree(d_s);
    cudaFree(d_message);
    cudaFree(d_pubkey_x);
    cudaFree(d_pubkey_y);
}


// --------------------------------------------------------------------------------
__global__ void VerifyBatchWrapper(
    uint32_t* results,
    cgbn_mem_t<256>* r,
    cgbn_mem_t<256>* s,
    cgbn_mem_t<256>* messages,
    cgbn_mem_t<256>* pubkey_x,
    cgbn_mem_t<256>* pubkey_y,
    uint32_t num_files)
{
    uint32_t instance = (blockIdx.x * blockDim.x + threadIdx.x) / TPI;
    if (instance >= num_files)
        return;

    context_t ctx(cgbn_monitor_t::cgbn_no_checks);
    env256_t  env(ctx);
    env256_t::cgbn_t R, S, MSG, PX, PY, P, N;

    cgbn_load(env, R, &r[instance]);
    cgbn_load(env, S, &s[instance]);
    cgbn_load(env, MSG, &messages[instance]);
    cgbn_load(env, PX, pubkey_x);
    cgbn_load(env, PY, pubkey_y);
    LoadP(env, P);
    LoadN(env, N);

    uint32_t res = _Verify(env, R, S, MSG, PX, PY, P, N);

    if (threadIdx.x % TPI == 0)
        results[instance] = res;
}

// --------------------------------------------------------------------------------
void VerifyBatchWrapper_CPU(
    uint32_t* h_results,
    uint64_t* h_r,
    uint64_t* h_s,
    uint64_t* h_messages,
    uint64_t* h_pubkey_x,
    uint64_t* h_pubkey_y,
    uint32_t  num_files)
{
    uint32_t* d_results;
    cgbn_mem_t<256>* d_r;
    cgbn_mem_t<256>* d_s;
    cgbn_mem_t<256>* d_messages;
    cgbn_mem_t<256>* d_pubkey_x;
    cgbn_mem_t<256>* d_pubkey_y;

    cudaMalloc(&d_results, num_files * sizeof(uint32_t));
    cudaMalloc(&d_r, num_files * sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_s, num_files * sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_messages, num_files * sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_pubkey_x, sizeof(cgbn_mem_t<256>));
    cudaMalloc(&d_pubkey_y, sizeof(cgbn_mem_t<256>));

    cudaMemcpy(d_r, h_r, num_files * sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_s, h_s, num_files * sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_messages, h_messages, num_files * sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_pubkey_x, h_pubkey_x, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);
    cudaMemcpy(d_pubkey_y, h_pubkey_y, sizeof(cgbn_mem_t<256>), cudaMemcpyHostToDevice);

    int threads_per_block = 32;
    int total_threads = num_files * TPI;
    int blocks = (total_threads + threads_per_block - 1) / threads_per_block;

    VerifyBatchWrapper << <blocks, threads_per_block >> > (
        d_results, d_r, d_s, d_messages, d_pubkey_x, d_pubkey_y, num_files);
    cudaDeviceSynchronize();

    cudaMemcpy(h_results, d_results, num_files * sizeof(uint32_t), cudaMemcpyDeviceToHost);

    cudaFree(d_results);
    cudaFree(d_r);
    cudaFree(d_s);
    cudaFree(d_messages);
    cudaFree(d_pubkey_x);
    cudaFree(d_pubkey_y);
}

// --------------------------------------------------------------------------------
// SHA256HashWrapper - hash any input size (must be multiple of 64 bytes for now)
// input: d_input, input_size (bytes), output: d_hash (4 x uint64_t, little-endian)
// --------------------------------------------------------------------------------
__global__ void SHA256HashWrapper(uint8_t* d_input, uint64_t input_size, uint64_t* d_hash)
{
    uint32_t s[8];
    uint32_t w[16];

    SHA256Initialize(s);

    // --- Process all complete 64-byte blocks ---
    uint64_t full_blocks = input_size / 64;
    for (uint64_t block = 0; block < full_blocks; block++) {
        for (int i = 0; i < 16; i++) {
            w[i] = ((uint32_t)d_input[block * 64 + i * 4] << 24) |
                ((uint32_t)d_input[block * 64 + i * 4 + 1] << 16) |
                ((uint32_t)d_input[block * 64 + i * 4 + 2] << 8) |
                ((uint32_t)d_input[block * 64 + i * 4 + 3]);
        }
        SHA256Transform(s, w);
    }

    // --- Handle partial last block + padding ---
    uint64_t remaining = input_size % 64;
    uint64_t bit_length = input_size * 8;

    // Zero out w
    for (int i = 0; i < 16; i++)
        w[i] = 0;

    // Copy remaining bytes into w
    for (uint64_t i = 0; i < remaining; i++) {
        uint64_t byte_pos = full_blocks * 64 + i;
        int word_idx = i / 4;
        int byte_idx = 3 - (i % 4); // big-endian
        w[word_idx] |= ((uint32_t)d_input[byte_pos] << (byte_idx * 8));
    }

    // Append 0x80 bit
    int word_idx = remaining / 4;
    int byte_idx = 3 - (remaining % 4);
    w[word_idx] |= (0x80u << (byte_idx * 8));

    // If padding + length fits in this block (remaining < 56)
    if (remaining < 56) {
        w[14] = (uint32_t)(bit_length >> 32);
        w[15] = (uint32_t)(bit_length & 0xFFFFFFFF);
        SHA256Transform(s, w);
    }
    else {
        // Need an extra block for the length
        SHA256Transform(s, w);

        for (int i = 0; i < 16; i++)
            w[i] = 0;
        w[14] = (uint32_t)(bit_length >> 32);
        w[15] = (uint32_t)(bit_length & 0xFFFFFFFF);
        SHA256Transform(s, w);
    }

    // --- Output as 4 x uint64_t little-endian limbs ---
    d_hash[0] = ((uint64_t)s[0] << 32) | s[1];
    d_hash[1] = ((uint64_t)s[2] << 32) | s[3];
    d_hash[2] = ((uint64_t)s[4] << 32) | s[5];
    d_hash[3] = ((uint64_t)s[6] << 32) | s[7];
}

// --------------------------------------------------------------------------------
void SHA256HashWrapper_CPU(uint8_t* h_input, uint64_t input_size, uint64_t* h_hash)
{
    uint8_t* d_input;
    uint64_t* d_hash;

    cudaMalloc(&d_input, input_size * sizeof(uint8_t));
    cudaMalloc(&d_hash, 4 * sizeof(uint64_t));

    cudaMemcpy(d_input, h_input, input_size * sizeof(uint8_t), cudaMemcpyHostToDevice);

    SHA256HashWrapper << <1, 1 >> > (d_input, input_size, d_hash);
    cudaDeviceSynchronize();

    cudaMemcpy(h_hash, d_hash, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);

    cudaFree(d_input);
    cudaFree(d_hash);
}

// --------------------------------------------------------------------------------
// SHA256BatchWrapper - hash multiple inputs in parallel
// Each thread handles one file
// d_input_flat: all files concatenated into one buffer
// d_offsets: start offset of each file in d_input_flat
// d_sizes: size of each file in bytes
// d_hashes: output array of hashes (4 x uint64_t per file)
// num_files: total number of files
// --------------------------------------------------------------------------------
__global__ void SHA256BatchWrapper(
    uint8_t* d_input_flat,
    uint64_t* d_offsets,
    uint64_t* d_sizes,
    uint64_t* d_hashes,
    uint32_t  num_files)
{
    uint32_t idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx >= num_files)
        return;

    uint8_t* input = d_input_flat + d_offsets[idx];
    uint64_t  input_size = d_sizes[idx];
    uint64_t* output = d_hashes + idx * 4;

    uint32_t s[8];
    uint32_t w[16];

    SHA256Initialize(s);

    // --- Process all complete 64-byte blocks ---
    uint64_t full_blocks = input_size / 64;
    for (uint64_t block = 0; block < full_blocks; block++) {
        for (int i = 0; i < 16; i++) {
            w[i] = ((uint32_t)input[block * 64 + i * 4] << 24) |
                ((uint32_t)input[block * 64 + i * 4 + 1] << 16) |
                ((uint32_t)input[block * 64 + i * 4 + 2] << 8) |
                ((uint32_t)input[block * 64 + i * 4 + 3]);
        }
        SHA256Transform(s, w);
    }

    // --- Handle partial last block + padding ---
    uint64_t remaining = input_size % 64;
    uint64_t bit_length = input_size * 8;

    for (int i = 0; i < 16; i++)
        w[i] = 0;

    for (uint64_t i = 0; i < remaining; i++) {
        uint64_t byte_pos = full_blocks * 64 + i;
        int word_idx = i / 4;
        int byte_idx = 3 - (i % 4);
        w[word_idx] |= ((uint32_t)input[byte_pos] << (byte_idx * 8));
    }

    int word_idx = remaining / 4;
    int byte_idx = 3 - (remaining % 4);
    w[word_idx] |= (0x80u << (byte_idx * 8));

    if (remaining < 56) {
        w[14] = (uint32_t)(bit_length >> 32);
        w[15] = (uint32_t)(bit_length & 0xFFFFFFFF);
        SHA256Transform(s, w);
    }
    else {
        SHA256Transform(s, w);
        for (int i = 0; i < 16; i++)
            w[i] = 0;
        w[14] = (uint32_t)(bit_length >> 32);
        w[15] = (uint32_t)(bit_length & 0xFFFFFFFF);
        SHA256Transform(s, w);
    }

    // --- Output ---
    output[0] = ((uint64_t)s[0] << 32) | s[1];
    output[1] = ((uint64_t)s[2] << 32) | s[3];
    output[2] = ((uint64_t)s[4] << 32) | s[5];
    output[3] = ((uint64_t)s[6] << 32) | s[7];
}

// --------------------------------------------------------------------------------
void SHA256BatchWrapper_CPU(
    std::vector<std::vector<uint8_t>>& h_inputs,
    uint64_t* h_hashes,
    uint32_t num_files)
{
    // --- Build flat buffer, offsets, sizes ---
    std::vector<uint64_t> h_offsets(num_files);
    std::vector<uint64_t> h_sizes(num_files);
    std::vector<uint8_t>  h_flat;

    uint64_t offset = 0;
    for (uint32_t i = 0; i < num_files; i++)
    {
        h_offsets[i] = offset;
        h_sizes[i] = h_inputs[i].size();
        h_flat.insert(h_flat.end(), h_inputs[i].begin(), h_inputs[i].end());
        offset += h_inputs[i].size();
    }

    // --- Allocate GPU memory ---
    uint8_t* d_input_flat;
    uint64_t* d_offsets;
    uint64_t* d_sizes;
    uint64_t* d_hashes;

    cudaMalloc(&d_input_flat, h_flat.size() * sizeof(uint8_t));
    cudaMalloc(&d_offsets, num_files * sizeof(uint64_t));
    cudaMalloc(&d_sizes, num_files * sizeof(uint64_t));
    cudaMalloc(&d_hashes, num_files * 4 * sizeof(uint64_t));

    // --- Copy to GPU ---
    cudaMemcpy(d_input_flat, h_flat.data(), h_flat.size() * sizeof(uint8_t), cudaMemcpyHostToDevice);
    cudaMemcpy(d_offsets, h_offsets.data(), num_files * sizeof(uint64_t), cudaMemcpyHostToDevice);
    cudaMemcpy(d_sizes, h_sizes.data(), num_files * sizeof(uint64_t), cudaMemcpyHostToDevice);

    // --- Launch kernel ---
    int threads_per_block = 32;
    int blocks = (num_files + threads_per_block - 1) / threads_per_block;
    SHA256BatchWrapper << <blocks, threads_per_block >> > (
        d_input_flat, d_offsets, d_sizes, d_hashes, num_files);
    cudaDeviceSynchronize();

    // --- Copy results back ---
    cudaMemcpy(h_hashes, d_hashes, num_files * 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);

    // --- Free GPU memory ---
    cudaFree(d_input_flat);
    cudaFree(d_offsets);
    cudaFree(d_sizes);
    cudaFree(d_hashes);
}

