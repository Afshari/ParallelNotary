#pragma once
#include <stdint.h>

// CPU-accessible declarations
void ModMultWrapper(uint64_t* r, uint64_t* a, uint64_t* b);
void ModMultSquareWrapper(uint64_t* r, uint64_t* a);

void ModMultWrapper_CPU(uint64_t* h_r, uint64_t* h_a, uint64_t* h_b);
