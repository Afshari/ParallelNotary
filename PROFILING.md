# ParallelNotary -- Profiling Results

## Tools Used

- **ncu** (NVIDIA Compute Profiler) → kernel-level metrics: SM throughput, memory bandwidth, roofline
- **nsys** (NVIDIA Nsight Systems) → system-level timeline: CPU/GPU overlap, thread activity, queue behavior (planned)

---

## Hardware

- **Instance:** AWS g4dn.xlarge
- **GPU:** NVIDIA Tesla T4 (16GB VRAM)
- **CUDA Driver:** 580.142 / nvcc 12.0
- **Compute Capability:** sm_75
- **OS:** Ubuntu 24.04.4 LTS

---

## ncu Configuration

```json
{
    "metrics": [
        "sm__throughput.avg.pct_of_peak_sustained_elapsed",
        "l1tex__throughput.avg.pct_of_peak_sustained_elapsed",
        "lts__throughput.avg.pct_of_peak_sustained_elapsed",
        "gpu__dram_throughput.avg.pct_of_peak_sustained_elapsed"
    ],
    "extra_args": "--target-processes all --launch-count 10"
}
```

`--launch-count 10` limits profiling to the first 10 kernel launches. Without it,
profiling a 100,000-file run takes 30+ minutes. With it: ~3 minutes. The first 10
launches are representative of steady-state behavior.

---

## Results

### Signing -- SM% vs batch size

| batch_size | SM throughput | DRAM throughput | Bound   |
|-----------:|--------------:|----------------:|:-------:|
| 500        | 4.0%          | ~0%             | compute |
| 1,000      | 6.8%          | ~0%             | compute |
| 2,000      | 8.6%          | ~0%             | compute |
| 5,000      | 8.7%          | ~0%             | compute |

### Verification -- SM% vs batch size

| batch_size | SM throughput | DRAM throughput | Bound   |
|-----------:|--------------:|----------------:|:-------:|
| 500        | 4.0%          | ~0%             | compute |
| 1,000      | 6.4%          | ~0%             | compute |
| 2,000      | 7.7%          | ~0%             | compute |
| 5,000      | 7.6%          | ~0%             | compute |

---

## Analysis

### DRAM throughput ~0%

All data fits in L1/L2 GPU cache. With 1KB files and batch sizes up to 5,000,
the working set is small enough that main memory is rarely accessed. This is
a positive result -- no slow DRAM trips are needed.

### SM throughput plateau at ~8-9%

SM% improves with batch size but plateaus between batch=2,000 and batch=5,000.
This ceiling is set by the CPU pipeline, not the GPU kernel itself.

The signing pipeline has three CPU-side stages before the GPU receives work:

```
ReaderThread → Queue → KGeneratorThread → Queue → HasherSignerThread (GPU) → Queue → WriterThread
```

The `KGeneratorThread` generates a random `k` value on the CPU for every file
before each GPU kernel launch. This CPU-side work is the primary bottleneck --
the GPU waits between batches rather than running continuously.

The verification pipeline has no KGeneratorThread:

```
ReaderThread → Queue → HasherVerifierThread (GPU) → Queue → WriterThread
```

Yet verification SM% is also ~4% at batch=500, confirming disk I/O also
contributes to idle time -- but KGeneratorThread is the primary signing
bottleneck.

### Thread block size has no impact

Profiling with threads_per_block=32 vs threads_per_block=128 produced identical
SM% (~4.0% and ~3.9% respectively). The bottleneck is upstream of the kernel,
so kernel launch configuration has no measurable effect.

---

## Impact on Benchmark Performance

The ncu findings directly motivated testing larger batch sizes in the benchmark.
Results for 200,000 files on Tesla T4:

| batch_size | Sign (s) | Verify (s) |
|-----------:|---------:|-----------:|
| 500        | 213      | 647        |
| 1,000      | 127      | 408        |
| 2,000      | 99       | 337        |
| 5,000      | 96       | 339        |

Signing improved by ~2.2x and verification by ~1.9x with no code changes --
configuration only. Published benchmark results use `batch_size=5000`.

---

## Future Optimizations

### Move k generation to the GPU
Generating the random `k` value per file on the GPU would eliminate the
KGeneratorThread bottleneck entirely. This would allow the GPU to run
continuously between batches and is expected to push SM% significantly higher.

### nsys timeline profiling
Running nsys would produce a visual timeline showing CPU thread activity, GPU
kernel execution, and queue depths simultaneously. This would confirm the
KGeneratorThread idle gaps and quantify the exact CPU/GPU overlap ratio.

### Parallel file copy
For large runs (1M+ files), copying files from staging to input is sequential
Python and takes ~16 minutes for 1M files. Parallelizing this with
`concurrent.futures` or similar would reduce real-world run time.