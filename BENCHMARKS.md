# ParallelNotary — Benchmark Results

## Hardware

### AWS Cloud
- Instance: g4dn.xlarge
- GPU: NVIDIA Tesla T4 (16GB VRAM)
- CUDA Driver: 13.0 / nvcc 12.0
- Compute Capability: sm_75
- OS: Ubuntu (Linux)

---

## Methodology

- **File type:** Random invoice text files (1KB each)
- **Signing algorithm:** ECDSA (secp256k1)
- **Hashing:** SHA-256 on GPU
- **Comparison:** GPG 2.2.27 (GnuPG), ECDSA secp256k1, single-threaded CPU
- **batch_size:** 500
- **threads_per_block:** 32
- **Measurement:** Wall-clock time via Python `time` module (GPU) and `date` (GPG)

---

## Results

### AWS — Tesla T4 (g4dn.xlarge)

#### Signing
| Files | PN Sign (s) | GPG Sign (s) | Speedup |
|-------|-------------|--------------|---------|
| 100,000 | 109 | 769 | 7.1x |
| 200,000 | 214 | 1597 | 7.5x |
| 500,000 | 534 | 4666 | 8.7x |
| 1,000,000 | 1065 | 11603 | 10.8x |
| 2,000,000 | 2128 | 36539 | 17.1x |

#### Verification
| Files | PN Verify (s) | GPG Verify (s) | Speedup |
|-------|---------------|----------------|---------|
| 100,000 | 327 | 653 | 2.0x |
| 200,000 | 653 | 1395 | 2.1x |
| 500,000 | 1629 | 4040 | 2.5x |
| 1,000,000 | 3255 | 10430 | 3.2x  |
| 2,000,000 | 6503 | 30331 | 4.6x |

---

## Key Findings



---

## Configuration Used

```json
{
    "file_sizes_kb": [1],
    "batch_sizes": [500],
    "threads_per_block": [32]
}
```


---

## Notes

