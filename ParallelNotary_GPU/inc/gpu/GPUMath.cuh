
#pragma once
#include <cuda.h>
#include <cuda_runtime.h>
#include <device_launch_parameters.h>
#include <stdint.h>
#include <stdio.h>
#include "cpu/GPUGroup.h"
#include <gmp.h>
#include <cgbn/cgbn.h>

#define NBBLOCK 5
static const int TPI = 4;
typedef cgbn_context_t<TPI>        context_t;
typedef cgbn_env_t<context_t, 256> env256_t;

// secp256k1 field prime P limbs (little-endian, 64-bit)
// P = 0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F
static const uint64_t P_LIMBS[4] = {
    0xFFFFFFFEFFFFFC2FULL,
    0xFFFFFFFFFFFFFFFFULL,
    0xFFFFFFFFFFFFFFFFULL,
    0xFFFFFFFFFFFFFFFFULL
};
// secp256k1 curve order N limbs (little-endian, 64-bit)
// N = 0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEBAAEDCE6AF48A03BBFD25E8CD0364141
static const uint64_t N_LIMBS[4] = {
    0xBFD25E8CD0364141ULL,
    0xBAAEDCE6AF48A03BULL,
    0xFFFFFFFFFFFFFFFEULL,
    0xFFFFFFFFFFFFFFFFULL
};


// ---------------------------------------------------------------------------------------
// Helper: load secp256k1 curve order N into a cgbn_t
__device__ void LoadN(env256_t& env, env256_t::cgbn_t& N)
{
    cgbn_set_ui32(env, N, 0);
    cgbn_insert_bits_ui32(env, N, N, 0, 32, 0xD0364141U);
    cgbn_insert_bits_ui32(env, N, N, 32, 32, 0xBFD25E8CU);
    cgbn_insert_bits_ui32(env, N, N, 64, 32, 0xAF48A03BU);
    cgbn_insert_bits_ui32(env, N, N, 96, 32, 0xBAAEDCE6U);
    cgbn_insert_bits_ui32(env, N, N, 128, 32, 0xFFFFFFFEU);
    cgbn_insert_bits_ui32(env, N, N, 160, 32, 0xFFFFFFFFU);
    cgbn_insert_bits_ui32(env, N, N, 192, 32, 0xFFFFFFFFU);
    cgbn_insert_bits_ui32(env, N, N, 224, 32, 0xFFFFFFFFU);
}

// Helper: load secp256k1 field prime P into a cgbn_t
__device__ void LoadP(env256_t& env, env256_t::cgbn_t& P)
{
    cgbn_set_ui32(env, P, 0);
    cgbn_insert_bits_ui32(env, P, P, 0, 32, 0xFFFFFC2FU);
    cgbn_insert_bits_ui32(env, P, P, 32, 32, 0xFFFFFFFEU);
    cgbn_insert_bits_ui32(env, P, P, 64, 32, 0xFFFFFFFFU);
    cgbn_insert_bits_ui32(env, P, P, 96, 32, 0xFFFFFFFFU);
    cgbn_insert_bits_ui32(env, P, P, 128, 32, 0xFFFFFFFFU);
    cgbn_insert_bits_ui32(env, P, P, 160, 32, 0xFFFFFFFFU);
    cgbn_insert_bits_ui32(env, P, P, 192, 32, 0xFFFFFFFFU);
    cgbn_insert_bits_ui32(env, P, P, 224, 32, 0xFFFFFFFFU);
}

// ---------------------------------------------------------------------------------------
// __device__ ModNeg256(r, a) — r = -a mod P
__device__ void ModNeg256(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& a,
    env256_t::cgbn_t& P)
{
    int32_t borrow = cgbn_sub(env, r, P, a);
    // if a > P (shouldn't happen for valid inputs), borrow=1, add P back
    if (borrow)
        cgbn_add(env, r, r, P);
}

// ---------------------------------------------------------------------------------------
// __device__ ModNeg256(r) — r = -r mod P  (in-place)
__device__ void ModNeg256(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& P)
{
    env256_t::cgbn_t tmp;
    cgbn_set(env, tmp, r);
    int32_t borrow = cgbn_sub(env, r, P, tmp);
    if (borrow)
        cgbn_add(env, r, r, P);
}

// ---------------------------------------------------------------------------------------
// __device__ ModSub256(r, a, b) — r = a - b mod P
// Called from within a CGBN cooperative group (TPI threads)
__device__ void ModSub256(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& a,
    env256_t::cgbn_t& b,
    env256_t::cgbn_t& P)
{
    int32_t borrow = cgbn_sub(env, r, a, b);
    if (borrow)
        cgbn_add(env, r, r, P);
}

// ---------------------------------------------------------------------------------------
// __device__ ModSub256(r, b) — r = r - b mod P  (in-place)
__device__ void ModSub256(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& b,
    env256_t::cgbn_t& P)
{
    int32_t borrow = cgbn_sub(env, r, r, b);
    if (borrow)
        cgbn_add(env, r, r, P);
}

// ---------------------------------------------------------------------------------------
#define SWAP(tmp,x,y) tmp = x; x = y; y = tmp;
#define MSK62 0x3FFFFFFFFFFFFFFF

// ---------------------------------------------------------------------------------------
// __device__ _ModInv — computes R = R^-1 mod P
__device__ void _ModInv(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& P)
{
    env256_t::cgbn_t X;
    cgbn_set(env, X, r);              // copy input
    cgbn_modular_inverse(env, r, X, P);
}

// ---------------------------------------------------------------------------------------
// __device__ _ModInvN — computes R = R^-1 mod N
__device__ void _ModInvN(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& N)
{
    env256_t::cgbn_t X;
    cgbn_set(env, X, r);
    cgbn_modular_inverse(env, r, X, N);
}

// ---------------------------------------------------------------------------------------
// __device__ _ModMult(r, a, b) — r = a * b mod P
__device__ void _ModMult(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& a,
    env256_t::cgbn_t& b,
    env256_t::cgbn_t& P)
{
    env256_t::cgbn_wide_t wide;
    cgbn_mul_wide(env, wide, a, b);    // full 512-bit product
    cgbn_rem_wide(env, r, wide, P);    // r = wide mod P
}

// ---------------------------------------------------------------------------------------
// __device__ _ModMult(r, a) — r = r * a mod P  (in-place)
__device__ void _ModMult(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& a,
    env256_t::cgbn_t& P)
{
    env256_t::cgbn_wide_t wide;
    cgbn_mul_wide(env, wide, r, a);
    cgbn_rem_wide(env, r, wide, P);
}

// ---------------------------------------------------------------------------------------
// __device__ _ModSqr(rp, up) — rp = up^2 mod P
__device__ void _ModSqr(env256_t& env,
    env256_t::cgbn_t& rp,
    env256_t::cgbn_t& up,
    env256_t::cgbn_t& P)
{
    env256_t::cgbn_wide_t wide;
    cgbn_sqr_wide(env, wide, up);      // full 512-bit square
    cgbn_rem_wide(env, rp, wide, P);   // rp = wide mod P
}


// ---------------------------------------------------------------------------------------
// __device__ _PointDouble(px, py) — (px, py) = 2*(px, py) on secp256k1
__device__ void _PointDouble(env256_t& env,
    env256_t::cgbn_t& px,
    env256_t::cgbn_t& py,
    env256_t::cgbn_t& P)
{
    env256_t::cgbn_t prev_px, prev_py, _p2, _s, dy, dx;
    env256_t::cgbn_t two, three;

    cgbn_set(env, prev_px, px);
    cgbn_set(env, prev_py, py);

    cgbn_set_ui32(env, two, 2);
    cgbn_set_ui32(env, three, 3);

    // slope = 3*px^2 * inv(2*py)
    _ModSqr(env, _p2, px, P);           // _p2 = px^2
    _ModMult(env, dy, _p2, three, P);   // dy  = 3 * px^2
    _ModMult(env, dx, py, two, P);      // dx  = 2 * py
    _ModInv(env, dx, P);                // dx  = inv(2*py)
    _ModMult(env, _s, dy, dx, P);       // s   = 3*px^2 * inv(2*py)

    // new_px = s^2 - 2*prev_px
    _ModSqr(env, _p2, _s, P);           // _p2 = s^2
    ModSub256(env, px, _p2, prev_px, P); // px  = s^2 - prev_px
    ModSub256(env, px, prev_px, P);      // px  = s^2 - 2*prev_px

    // new_py = s*(prev_px - new_px) - prev_py
    ModSub256(env, py, prev_px, px, P);  // py  = prev_px - new_px
    _ModMult(env, py, _s, P);            // py  = s * (prev_px - new_px)
    ModSub256(env, py, prev_py, P);      // py  = s*(prev_px-new_px) - prev_py
}

// ---------------------------------------------------------------------------------------
// __device__ _PointAdd(px, py, qx, qy) — (px,py) = (px,py) + (qx,qy)
__device__ void _PointAdd(env256_t& env,
    env256_t::cgbn_t& px,
    env256_t::cgbn_t& py,
    env256_t::cgbn_t& qx,
    env256_t::cgbn_t& qy,
    env256_t::cgbn_t& P)
{
    env256_t::cgbn_t prev_px, prev_py, _p2, _s, dy, dx;

    cgbn_set(env, prev_px, px);
    cgbn_set(env, prev_py, py);

    // slope = (qy - py) * inv(qx - px)
    ModSub256(env, dx, qx, px, P);      // dx = qx - px
    _ModInv(env, dx, P);                // dx = inv(qx - px)
    ModSub256(env, dy, qy, py, P);      // dy = qy - py
    _ModMult(env, _s, dy, dx, P);       // s  = dy * inv(dx)

    // new_px = s^2 - px - qx
    _ModSqr(env, _p2, _s, P);           // _p2 = s^2
    ModSub256(env, px, _p2, prev_px, P); // px  = s^2 - prev_px
    ModSub256(env, px, qx, P);           // px  = s^2 - prev_px - qx

    // new_py = s*(prev_px - new_px) - prev_py
    ModSub256(env, py, prev_px, px, P);  // py  = prev_px - new_px
    _ModMult(env, py, _s, P);            // py  = s * (prev_px - new_px)
    ModSub256(env, py, prev_py, P);      // py  = s*(prev_px-new_px) - prev_py
}

// ---------------------------------------------------------------------------------------
// __device__ _ComputePublicKey(px, py, privkey)
__device__ void _ComputePublicKey(env256_t& env,
    env256_t::cgbn_t& px,
    env256_t::cgbn_t& py,
    env256_t::cgbn_t& privkey,
    env256_t::cgbn_t& P)
{
    env256_t::cgbn_t ax, ay;
    bool first = true;

    // Load G as starting addend
    cgbn_load(env, ax, (cgbn_mem_t<256>*)Gx);
    cgbn_load(env, ay, (cgbn_mem_t<256>*)Gy);

    for (int i = 0; i < 256; i++) {
        // extract bit i from privkey
        uint32_t limb = cgbn_extract_bits_ui32(env, privkey, i, 1);
        bool isOne = (limb == 1);

        if (isOne) {
            if (first) {
                cgbn_set(env, px, ax);
                cgbn_set(env, py, ay);
                first = false;
            }
            else {
                _PointAdd(env, px, py, ax, ay, P);
            }
        }

        _PointDouble(env, ax, ay, P);
    }
}


// ---------------------------------------------------------------------------------------
// __device__ ModSubN(r, a, b) — r = a - b mod N
__device__ void ModSubN(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& a,
    env256_t::cgbn_t& b,
    env256_t::cgbn_t& N)
{
    int32_t borrow = cgbn_sub(env, r, a, b);
    if (borrow)
        cgbn_add(env, r, r, N);
}

// ---------------------------------------------------------------------------------------
// __device__ ModSubN(r, b) — r = r - b mod N  (in-place)
__device__ void ModSubN(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& b,
    env256_t::cgbn_t& N)
{
    int32_t borrow = cgbn_sub(env, r, r, b);
    if (borrow)
        cgbn_add(env, r, r, N);
}

// ---------------------------------------------------------------------------------------
// __device__ ModNegN(r, a) — r = -a mod N
// -a mod N = N - a = 0 - a mod N
__device__ void ModNegN(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& a,
    env256_t::cgbn_t& N)
{
    // 0 - a mod N: ModSubN handles underflow by adding N back
    // when a=0: 0-0=0, no correction needed -> result=0
    // when a>0: 0-a underflows, add N back -> result=N-a
    env256_t::cgbn_t zero;
    cgbn_set_ui32(env, zero, 0);
    ModSubN(env, r, zero, a, N);
}

// __device__ ModNegN(r) — r = -r mod N  (in-place)
__device__ void ModNegN(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& N)
{
    env256_t::cgbn_t zero, tmp;
    cgbn_set_ui32(env, zero, 0);
    cgbn_set(env, tmp, r);
    ModSubN(env, r, zero, tmp, N);
}


// ---------------------------------------------------------------------------------------
// __device__ _ModMultN — r = a * b mod N
__device__ void _ModMultN(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& a,
    env256_t::cgbn_t& b,
    env256_t::cgbn_t& N)
{
    env256_t::cgbn_wide_t wide;
    cgbn_mul_wide(env, wide, a, b);  // full 512-bit product
    cgbn_rem_wide(env, r, wide, N);  // r = wide mod N
}



