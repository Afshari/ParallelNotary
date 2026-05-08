#pragma once
#include <stdint.h>

// CPU-accessible declarations
void ModMultSquareWrapper(uint64_t* r, uint64_t* a);

void ModInvWrapper_CPU(uint64_t* h_r);
void ModInvNWrapper_CPU(uint64_t* h_r);
void ModSubWrapper_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b);
void ModSubInPlaceWrapper_CPU(uint64_t* h_r, uint64_t* h_b);
void ModNegWrapper_CPU(uint64_t* h_r, uint64_t* h_a);
void ModNegInPlaceWrapper_CPU(uint64_t* h_r);
void ModSqrWrapper_CPU(uint64_t* h_rp, uint64_t* h_up);
void PointDoubleWrapper_CPU(uint64_t* h_px, uint64_t* h_py);
void PointAddWrapper_CPU(uint64_t* h_px, uint64_t* h_py, uint64_t* h_qx, uint64_t* h_qy);
void ComputePublicKeyWrapper_CPU(uint64_t* h_px, uint64_t* h_py, uint64_t* h_privkey);
void ModSubNWrapper_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b);
void ModSubNInPlaceWrapper_CPU(uint64_t* h_r, uint64_t* h_b);
void ModNegNWrapper_CPU(uint64_t* h_r, uint64_t* h_a);
void ModNegNInPlaceWrapper_CPU(uint64_t* h_r);
void ModMultWrapper_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b);
void ModMultInPlaceWrapper_CPU(uint64_t* h_r, uint64_t* h_a);
void ModMultNWrapper_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b);
