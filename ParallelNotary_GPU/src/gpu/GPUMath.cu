#include "gpu/GPUMath.cuh"


// Wrapper for r = a * a (squaring)
__global__ void ModMultSquareWrapper(uint64_t* r, uint64_t* a)
{
    _ModMult(r, a);
}

// Wrapper for r = a * b
__global__ void ModMultWrapper(uint64_t* r, uint64_t* a, uint64_t* b)
{
    _ModMult(r, a, b);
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

// Wrapper for GPU (global kernel)
__global__ void ModInvWrapper(uint64_t* R) {
    _ModInv(R);
}

// Wrapper for CPU (host function to call from GoogleTest)
void ModInvWrapper_CPU(uint64_t* h_r) {
    uint64_t* d_r;

    cudaMalloc(&d_r, NBBLOCK * sizeof(uint64_t));
    cudaMemcpy(d_r, h_r, NBBLOCK * sizeof(uint64_t), cudaMemcpyHostToDevice);

    ModInvWrapper << <1, 1 >> > (d_r);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, NBBLOCK * sizeof(uint64_t), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
}

// Wrapper for r = a - b mod P
__global__ void ModSubWrapper(uint64_t* r, uint64_t* a, uint64_t* b) {
    ModSub256(r, a, b);
}

void ModSubWrapper_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b) {
    uint64_t* d_r, * d_a, * d_b;

    cudaMalloc(&d_r, 4 * sizeof(uint64_t));
    cudaMalloc(&d_a, 4 * sizeof(uint64_t));
    cudaMalloc(&d_b, 4 * sizeof(uint64_t));

    cudaMemcpy(d_a, h_a, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    cudaMemcpy(d_b, h_b, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);

    ModSubWrapper << <1, 1 >> > (d_r, d_a, d_b);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_a);
    cudaFree(d_b);
}

// Wrapper for r = r - b mod P (in-place)
__global__ void ModSubInPlaceWrapper(uint64_t* r, uint64_t* b) {
    ModSub256(r, b);
}

void ModSubInPlaceWrapper_CPU(uint64_t* h_r, uint64_t* h_b) {
    uint64_t* d_r, * d_b;

    cudaMalloc(&d_r, 4 * sizeof(uint64_t));
    cudaMalloc(&d_b, 4 * sizeof(uint64_t));

    cudaMemcpy(d_r, h_r, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    cudaMemcpy(d_b, h_b, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);

    ModSubInPlaceWrapper << <1, 1 >> > (d_r, d_b);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_b);
}

// Wrapper for r = -a mod P
__global__ void ModNegWrapper(uint64_t* r, uint64_t* a) {
    ModNeg256(r, a);
}

void ModNegWrapper_CPU(uint64_t* h_r, uint64_t* h_a) {
    uint64_t* d_r, * d_a;

    cudaMalloc(&d_r, 4 * sizeof(uint64_t));
    cudaMalloc(&d_a, 4 * sizeof(uint64_t));

    cudaMemcpy(d_a, h_a, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);

    ModNegWrapper << <1, 1 >> > (d_r, d_a);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
    cudaFree(d_a);
}

// Wrapper for r = -r mod P (in-place)
__global__ void ModNegInPlaceWrapper(uint64_t* r) {
    ModNeg256(r);
}

void ModNegInPlaceWrapper_CPU(uint64_t* h_r) {
    uint64_t* d_r;

    cudaMalloc(&d_r, 4 * sizeof(uint64_t));

    cudaMemcpy(d_r, h_r, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);

    ModNegInPlaceWrapper << <1, 1 >> > (d_r);
    cudaDeviceSynchronize();

    cudaMemcpy(h_r, d_r, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);

    cudaFree(d_r);
}

// Wrapper for rp = up^2 mod P
__global__ void ModSqrWrapper(uint64_t* rp, uint64_t* up) {
    _ModSqr(rp, up);
}

void ModSqrWrapper_CPU(uint64_t* h_rp, uint64_t* h_up) {
    uint64_t* d_rp, * d_up;

    cudaMalloc(&d_rp, 4 * sizeof(uint64_t));
    cudaMalloc(&d_up, 4 * sizeof(uint64_t));

    cudaMemcpy(d_up, h_up, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);

    ModSqrWrapper << <1, 1 >> > (d_rp, d_up);
    cudaDeviceSynchronize();

    cudaMemcpy(h_rp, d_rp, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);

    cudaFree(d_rp);
    cudaFree(d_up);
}

__global__ void PointDoubleWrapper(uint64_t* px, uint64_t* py) {
    _PointDouble(px, py);
}

void PointDoubleWrapper_CPU(uint64_t* h_px, uint64_t* h_py) {
    uint64_t* d_px, * d_py;

    cudaMalloc(&d_px, 4 * sizeof(uint64_t));
    cudaMalloc(&d_py, 4 * sizeof(uint64_t));

    cudaMemcpy(d_px, h_px, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    cudaMemcpy(d_py, h_py, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);

    PointDoubleWrapper << <1, 1 >> > (d_px, d_py);
    cudaDeviceSynchronize();

    cudaMemcpy(h_px, d_px, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);
    cudaMemcpy(h_py, d_py, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);

    cudaFree(d_px);
    cudaFree(d_py);
}

__global__ void PointAddWrapper(uint64_t* px, uint64_t* py, uint64_t* qx, uint64_t* qy) {
    _PointAdd(px, py, qx, qy);
}

void PointAddWrapper_CPU(uint64_t* h_px, uint64_t* h_py, uint64_t* h_qx, uint64_t* h_qy) {
    uint64_t* d_px, * d_py, * d_qx, * d_qy;

    cudaMalloc(&d_px, 4 * sizeof(uint64_t));
    cudaMalloc(&d_py, 4 * sizeof(uint64_t));
    cudaMalloc(&d_qx, 4 * sizeof(uint64_t));
    cudaMalloc(&d_qy, 4 * sizeof(uint64_t));

    cudaMemcpy(d_px, h_px, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    cudaMemcpy(d_py, h_py, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    cudaMemcpy(d_qx, h_qx, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    cudaMemcpy(d_qy, h_qy, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);

    PointAddWrapper << <1, 1 >> > (d_px, d_py, d_qx, d_qy);
    cudaDeviceSynchronize();

    cudaMemcpy(h_px, d_px, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);
    cudaMemcpy(h_py, d_py, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);

    cudaFree(d_px);
    cudaFree(d_py);
    cudaFree(d_qx);
    cudaFree(d_qy);
}

__global__ void ComputePublicKeyWrapper(uint64_t* px, uint64_t* py, uint64_t* privkey) {
    _ComputePublicKey(px, py, privkey);
}

void ComputePublicKeyWrapper_CPU(uint64_t* h_px, uint64_t* h_py, uint64_t* h_privkey) {
    uint64_t* d_px, * d_py, * d_privkey;

    cudaMalloc(&d_px, 4 * sizeof(uint64_t));
    cudaMalloc(&d_py, 4 * sizeof(uint64_t));
    cudaMalloc(&d_privkey, 4 * sizeof(uint64_t));

    cudaMemcpy(d_privkey, h_privkey, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);

    ComputePublicKeyWrapper << <1, 1 >> > (d_px, d_py, d_privkey);
    cudaDeviceSynchronize();

    cudaMemcpy(h_px, d_px, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);
    cudaMemcpy(h_py, d_py, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);

    cudaFree(d_px);
    cudaFree(d_py);
    cudaFree(d_privkey);
}

__global__ void ModSubNWrapper(uint64_t* r, uint64_t* a, uint64_t* b) {
    ModSubN(r, a, b);
}

void ModSubNWrapper_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b) {
    uint64_t* d_r, * d_a, * d_b;
    cudaMalloc(&d_r, 4 * sizeof(uint64_t));
    cudaMalloc(&d_a, 4 * sizeof(uint64_t));
    cudaMalloc(&d_b, 4 * sizeof(uint64_t));
    cudaMemcpy(d_a, h_a, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    cudaMemcpy(d_b, h_b, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    ModSubNWrapper << <1, 1 >> > (d_r, d_a, d_b);
    cudaDeviceSynchronize();
    cudaMemcpy(h_r, d_r, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);
    cudaFree(d_r); cudaFree(d_a); cudaFree(d_b);
}

__global__ void ModSubNInPlaceWrapper(uint64_t* r, uint64_t* b) {
    ModSubN(r, b);
}

void ModSubNInPlaceWrapper_CPU(uint64_t* h_r, uint64_t* h_b) {
    uint64_t* d_r, * d_b;
    cudaMalloc(&d_r, 4 * sizeof(uint64_t));
    cudaMalloc(&d_b, 4 * sizeof(uint64_t));
    cudaMemcpy(d_r, h_r, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    cudaMemcpy(d_b, h_b, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    ModSubNInPlaceWrapper << <1, 1 >> > (d_r, d_b);
    cudaDeviceSynchronize();
    cudaMemcpy(h_r, d_r, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);
    cudaFree(d_r); cudaFree(d_b);
}

__global__ void ModNegNWrapper(uint64_t* r, uint64_t* a) {
    ModNegN(r, a);
}

void ModNegNWrapper_CPU(uint64_t* h_r, uint64_t* h_a) {
    uint64_t* d_r, * d_a;
    cudaMalloc(&d_r, 4 * sizeof(uint64_t));
    cudaMalloc(&d_a, 4 * sizeof(uint64_t));
    cudaMemcpy(d_a, h_a, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    ModNegNWrapper << <1, 1 >> > (d_r, d_a);
    cudaDeviceSynchronize();
    cudaMemcpy(h_r, d_r, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);
    cudaFree(d_r); cudaFree(d_a);
}

__global__ void ModNegNInPlaceWrapper(uint64_t* r) {
    ModNegN(r);
}

void ModNegNInPlaceWrapper_CPU(uint64_t* h_r) {
    uint64_t* d_r;
    cudaMalloc(&d_r, 4 * sizeof(uint64_t));
    cudaMemcpy(d_r, h_r, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    ModNegNInPlaceWrapper << <1, 1 >> > (d_r);
    cudaDeviceSynchronize();
    cudaMemcpy(h_r, d_r, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);
    cudaFree(d_r);
}

__global__ void ModMultNWrapper(uint64_t* r, uint64_t* a, uint64_t* b) {
    _ModMultN(r, a, b);
}

void ModMultNWrapper_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b) {
    uint64_t* d_r, * d_a, * d_b;
    cudaMalloc(&d_r, 4 * sizeof(uint64_t));
    cudaMalloc(&d_a, 4 * sizeof(uint64_t));
    cudaMalloc(&d_b, 4 * sizeof(uint64_t));
    cudaMemcpy(d_a, h_a, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    cudaMemcpy(d_b, h_b, 4 * sizeof(uint64_t), cudaMemcpyHostToDevice);
    ModMultNWrapper << <1, 1 >> > (d_r, d_a, d_b);
    cudaDeviceSynchronize();
    cudaMemcpy(h_r, d_r, 4 * sizeof(uint64_t), cudaMemcpyDeviceToHost);
    cudaFree(d_r); cudaFree(d_a); cudaFree(d_b);
}

