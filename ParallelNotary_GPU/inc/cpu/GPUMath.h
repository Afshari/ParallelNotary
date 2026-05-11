#pragma once
#include <stdint.h>
#include <vector>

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
void SignWrapper_CPU(uint64_t* h_r, uint64_t* h_s, uint64_t* h_message, 
	uint64_t* h_privkey, uint64_t* h_k);
void VerifyWrapper_CPU(uint32_t* h_result, uint64_t* h_r, uint64_t* h_s,
    uint64_t* h_message, uint64_t* h_pubkey_x, uint64_t* h_pubkey_y);

void SignStep1Wrapper_CPU(uint64_t* h_rx, uint64_t* h_ry, uint64_t* h_k);
void SignStep2Wrapper_CPU(uint64_t* h_r, uint64_t* h_rx);
void SignStep3Wrapper_CPU(uint32_t* h_result, uint64_t* h_r);
void SignStep4Wrapper_CPU(uint64_t* h_k_inv, uint64_t* h_k);
void SignStep5Wrapper_CPU(uint64_t* h_tmp, uint64_t* h_r, uint64_t* h_privkey);
void SignStep6Wrapper_CPU(uint64_t* h_inner, uint64_t* h_message, uint64_t* h_tmp);
void SignStep7Wrapper_CPU(uint64_t* h_s, uint64_t* h_k_inv, uint64_t* h_inner);
void SHA256HashWrapper_CPU(uint8_t* h_input, uint64_t input_size, uint64_t* h_hash);
void SHA256BatchWrapper_CPU(std::vector<std::vector<uint8_t>>& h_inputs, uint64_t* h_hashes, 
                            uint32_t num_files, uint32_t  threads_per_block);
void SignBatchWrapper_CPU(uint64_t* h_r, uint64_t* h_s, uint64_t* h_messages, uint64_t* h_privkey, 
                            uint64_t* h_k, uint32_t num_files, uint32_t  threads_per_block);
void VerifyBatchWrapper_CPU(uint32_t* h_results, uint64_t* h_r, uint64_t* h_s, uint64_t* h_messages, 
        uint64_t* h_pubkey_x, uint64_t* h_pubkey_y, uint32_t num_files, uint32_t  threads_per_block);