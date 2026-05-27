
#pragma once
#include <stdio.h>
#include "cpu/GPUGroup.h"
#include "gpu/Arithmetic.cuh"
#include "GPUHash.h"

// ---------------------------------------------------------------------------------------
#define SWAP(tmp,x,y) tmp = x; x = y; y = tmp;
#define MSK62 0x3FFFFFFFFFFFFFFF


// ---------------------------------------------------------------------------------------
// __device__ _PointDouble(px, py) 
// (px, py) = 2*(px, py) on secp256k1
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
// __device__ _PointAdd(px, py, qx, qy) 
// (px,py) = (px,py) + (qx,qy)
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
// __device__ _PointScalarMult 
// result = scalar * (base_x, base_y)
// General scalar multiplication for any base point
__device__ void _PointScalarMult(env256_t& env,
    env256_t::cgbn_t& rx,
    env256_t::cgbn_t& ry,
    env256_t::cgbn_t& base_x,
    env256_t::cgbn_t& base_y,
    env256_t::cgbn_t& scalar,
    env256_t::cgbn_t& P)
{
    env256_t::cgbn_t ax, ay;
    bool first = true;

    cgbn_set(env, ax, base_x);
    cgbn_set(env, ay, base_y);

    for (int i = 0; i < 256; i++) {
        uint32_t bit = cgbn_extract_bits_ui32(env, scalar, i, 1);

        if (bit == 1) {
            if (first) {
                cgbn_set(env, rx, ax);
                cgbn_set(env, ry, ay);
                first = false;
            }
            else {
                _PointAdd(env, rx, ry, ax, ay, P);
            }
        }

        _PointDouble(env, ax, ay, P);
    }
}


// ---------------------------------------------------------------------------------------
// __device__ _ComputePublicKey(px, py, privkey)
__device__ void _ComputePublicKey(env256_t& env,
    env256_t::cgbn_t& px,
    env256_t::cgbn_t& py,
    env256_t::cgbn_t& privkey,
    env256_t::cgbn_t& P) {

    env256_t::cgbn_t gx, gy;
    cgbn_load(env, gx, (cgbn_mem_t<256>*)Gx);
    cgbn_load(env, gy, (cgbn_mem_t<256>*)Gy);
    _PointScalarMult(env, px, py, gx, gy, privkey, P);
}

// ---------------------------------------------------------------------------------------
// __device__ _Sign(r, s, message, privkey, k)
__device__ void _Sign(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& s,
    env256_t::cgbn_t& message,
    env256_t::cgbn_t& privkey,
    env256_t::cgbn_t& k,
    env256_t::cgbn_t& P,
    env256_t::cgbn_t& N)
{
    env256_t::cgbn_t rx, ry, k_inv, k_saved, tmp, inner, correction;

    // Save k before _ComputePublicKey uses it
    cgbn_set(env, k_saved, k);

    // Step 1: r_point = k * G
    _ComputePublicKey(env, rx, ry, k, P);

    // Step 2: r = r_point.x mod n
    cgbn_rem(env, r, rx, N);

    // Step 3: k_inv = inv(k) mod n - use saved k!
    cgbn_set(env, k_inv, k_saved);
    _ModInvN(env, k_inv, N);

    // Step 4: tmp = r * privkey mod n
    _ModMultN(env, tmp, r, privkey, N);

    // Step 5/6: inner = (message + tmp) mod n
    // message + tmp can overflow 256 bits 
    // handle carry explicitly
    int32_t carry = cgbn_add(env, inner, message, tmp);
    if (carry) {
        // Add 2^256 mod n = 0x14551231950b75fc4402da1732fc9bebf
        cgbn_set_ui32(env, correction, 0);
        cgbn_insert_bits_ui32(env, correction, correction, 0, 32, 0x2FC9BEBFu);
        cgbn_insert_bits_ui32(env, correction, correction, 32, 32, 0x402DA173u);
        cgbn_insert_bits_ui32(env, correction, correction, 64, 32, 0x50B75FC4u);
        cgbn_insert_bits_ui32(env, correction, correction, 96, 32, 0x45512319u);
        cgbn_insert_bits_ui32(env, correction, correction, 128, 32, 0x00000001u);
        cgbn_add(env, inner, inner, correction);
    }
    cgbn_rem(env, inner, inner, N);

    // Step 7: s = k_inv * inner mod n
    _ModMultN(env, s, k_inv, inner, N);
}

// ---------------------------------------------------------------------------------------
// __device__ _Verify 
// returns 1 if valid, 0 if not
__device__ uint32_t _Verify(env256_t& env,
    env256_t::cgbn_t& r,
    env256_t::cgbn_t& s,
    env256_t::cgbn_t& message,
    env256_t::cgbn_t& pubkey_x,
    env256_t::cgbn_t& pubkey_y,
    env256_t::cgbn_t& P,
    env256_t::cgbn_t& N)
{
    env256_t::cgbn_t s_inv, u, v, cx, cy, ux, uy;

    // s_inv = inv(s) mod n
    cgbn_set(env, s_inv, s);
    _ModInvN(env, s_inv, N);

    // u = message * s_inv mod n
    _ModMultN(env, u, message, s_inv, N);

    // v = r * s_inv mod n
    _ModMultN(env, v, r, s_inv, N);

    // cx,cy = u*G
    _PointScalarMult(env, cx, cy, pubkey_x, pubkey_y, u, P);
    // wait - u*G needs G not pubkey. Let me fix:
    env256_t::cgbn_t gx, gy;
    cgbn_load(env, gx, (cgbn_mem_t<256>*)Gx);
    cgbn_load(env, gy, (cgbn_mem_t<256>*)Gy);

    _PointScalarMult(env, cx, cy, gx, gy, u, P);       // cx,cy = u*G
    _PointScalarMult(env, ux, uy, pubkey_x, pubkey_y, v, P); // ux,uy = v*pubkey

    // c_point = u*G + v*pubkey
    _PointAdd(env, cx, cy, ux, uy, P);

    // check c_point.x mod n == r
    cgbn_rem(env, cx, cx, N);
    return cgbn_equals(env, cx, r) ? 1 : 0;
}


