#pragma once
#include <cuda.h>
#include <cuda_runtime.h>
#include <device_launch_parameters.h>
#include <stdint.h>
#include <gmp.h>
#include <cgbn/cgbn.h>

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
__device__ __forceinline__ void LoadN(env256_t& env, env256_t::cgbn_t& N)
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
__device__ __forceinline__ void LoadP(env256_t& env, env256_t::cgbn_t& P)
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
// __device__ ModNeg256(r, a) 
// r = -a mod P
__device__ __forceinline__ void ModNeg256(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& a,
    env256_t::cgbn_t& P)
{
    int32_t borrow = cgbn_sub(env, r, P, a);
    if (borrow)
        cgbn_add(env, r, r, P);
}

// ---------------------------------------------------------------------------------------
// __device__ ModNeg256(r) 
// r = -r mod P  (in-place)
__device__ __forceinline__ void ModNeg256(env256_t& env,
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
// __device__ ModSub256(r, a, b) 
// r = a - b mod P
// Called from within a CGBN cooperative group (TPI threads)
__device__ __forceinline__ void ModSub256(env256_t& env,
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
// __device__ ModSub256(r, b) 
// r = r - b mod P  (in-place)
__device__ __forceinline__ void ModSub256(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& b,
    env256_t::cgbn_t& P)
{
    int32_t borrow = cgbn_sub(env, r, r, b);
    if (borrow)
        cgbn_add(env, r, r, P);
}

// ---------------------------------------------------------------------------------------
// __device__ _ModInv 
// computes R = R^-1 mod P
__device__ __forceinline__ void _ModInv(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& P)
{
    env256_t::cgbn_t X;
    cgbn_set(env, X, r);
    cgbn_modular_inverse(env, r, X, P);
}

// ---------------------------------------------------------------------------------------
// __device__ _ModInvN 
// computes R = R^-1 mod N
__device__ __forceinline__ void _ModInvN(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& N)
{
    env256_t::cgbn_t X;
    cgbn_set(env, X, r);
    cgbn_modular_inverse(env, r, X, N);
}

// ---------------------------------------------------------------------------------------
// __device__ _ModMult(r, a, b) 
// r = a * b mod P
__device__ __forceinline__ void _ModMult(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& a,
    env256_t::cgbn_t& b,
    env256_t::cgbn_t& P)
{
    env256_t::cgbn_wide_t wide;
    cgbn_mul_wide(env, wide, a, b);
    cgbn_rem_wide(env, r, wide, P);
}

// ---------------------------------------------------------------------------------------
// __device__ _ModMult(r, a) 
// r = r * a mod P  (in-place)
__device__ __forceinline__ void _ModMult(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& a,
    env256_t::cgbn_t& P)
{
    env256_t::cgbn_wide_t wide;
    cgbn_mul_wide(env, wide, r, a);
    cgbn_rem_wide(env, r, wide, P);
}

// ---------------------------------------------------------------------------------------
// __device__ _ModSqr(rp, up) 
// rp = up^2 mod P
__device__ __forceinline__ void _ModSqr(env256_t& env,
    env256_t::cgbn_t& rp,
    env256_t::cgbn_t& up,
    env256_t::cgbn_t& P)
{
    env256_t::cgbn_wide_t wide;
    cgbn_sqr_wide(env, wide, up);
    cgbn_rem_wide(env, rp, wide, P);
}

// ---------------------------------------------------------------------------------------
// __device__ ModSubN(r, a, b) 
// r = a - b mod N
__device__ __forceinline__ void ModSubN(env256_t& env,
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
// __device__ ModSubN(r, b) 
// r = r - b mod N  (in-place)
__device__ __forceinline__ void ModSubN(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& b,
    env256_t::cgbn_t& N)
{
    int32_t borrow = cgbn_sub(env, r, r, b);
    if (borrow)
        cgbn_add(env, r, r, N);
}

// ---------------------------------------------------------------------------------------
// __device__ ModNegN(r, a) 
// r = -a mod N
// -a mod N = N - a = 0 - a mod N
__device__ __forceinline__ void ModNegN(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& a,
    env256_t::cgbn_t& N)
{
    env256_t::cgbn_t zero;
    cgbn_set_ui32(env, zero, 0);
    ModSubN(env, r, zero, a, N);
}

// ---------------------------------------------------------------------------------------
// __device__ ModNegN(r) 
// r = -r mod N  (in-place)
__device__ __forceinline__ void ModNegN(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& N)
{
    env256_t::cgbn_t zero, tmp;
    cgbn_set_ui32(env, zero, 0);
    cgbn_set(env, tmp, r);
    ModSubN(env, r, zero, tmp, N);
}

// ---------------------------------------------------------------------------------------
// __device__ _ModMultN 
// r = a * b mod N
__device__ __forceinline__ void _ModMultN(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& a,
    env256_t::cgbn_t& b,
    env256_t::cgbn_t& N)
{
    env256_t::cgbn_wide_t wide;
    cgbn_mul_wide(env, wide, a, b);
    cgbn_rem_wide(env, r, wide, N);
}