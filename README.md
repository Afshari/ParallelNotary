# ParallelNotary

A GPU-accelerated file signing and verification system built in C++20 and CUDA. ParallelNotary hashes files using SHA-256 and signs them using ECDSA (secp256k1) — entirely on the GPU — achieving up to **25.7x faster signing** and **8.9x faster verification** compared to GPG on the same hardware. ECDSA (secp256k1) is implemented from scratch in CUDA.

---

## Benchmark Highlights

Tested on AWS g4dn.xlarge (NVIDIA Tesla T4), batch size 5000, 1KB files:

| Files | ParallelNotary (s) | GPG (s) | Faster Than GPG |
|------:|-------------------:|--------:|:---------------:|
| 100,000 | 50 | 769 | 15.4x |
| 500,000 | 238 | 4,666 | 19.6x |
| 1,000,000 | 503 | 11,603 | 23.1x |
| 2,000,000 | 1,419 | 36,539 | 25.7x |

Speedup improves with scale as GPU parallelism is more fully utilized. Zero failures across all runs. Full results including verification → [BENCHMARK.md](BENCHMARK.md)

Profiling results (ncu, batch size analysis, bottleneck findings) → [PROFILING.md](PROFILING.md)

---

## How It Works

ParallelNotary processes files through two multi-threaded pipelines. Each pipeline uses a thread-safe queue to pass batches of files between stages, keeping the GPU fully utilized while I/O happens in parallel.


![Pipeline Architecture](docs/pipelines.svg)

**Signing pipeline:**
- Reads plain files from `input_dir`
- Generates a random `k` value per file (required for ECDSA)
- Hashes each file with SHA-256 and signs with ECDSA (secp256k1) on the GPU
- Writes `[r: 32 bytes][s: 32 bytes][original data]` as `.signed` files to `output_dir`

**Verification pipeline:**
- Reads `.signed` files from `output_dir`
- Extracts the `r` and `s` signature components and the original data
- Hashes and verifies the signature on the GPU
- Writes `report.csv` with `filename, status` (pass/fail) for every file

---

## Project Structure

```
ParallelNotary/
├── ParallelNotary/          # Entry point (main.cpp)
├── ParallelNotary_CPU/      # CPU-side classes: pipelines, threads, file I/O, config
├── ParallelNotary_GPU/      # GPU kernels: SHA-256 hashing, ECDSA sign/verify (Math.cu)
├── ParallelNotary_Tests/    # GoogleTest unit tests (167 passing)
├── ParallelNotary_Bench/    # Python benchmarking and profiling tools
├── config.json              # Runtime configuration (git assume-unchanged)
├── keys.json                # ECDSA key pair
├── CMakeLists.txt           # Linux / Docker build
├── Dockerfile               # NVIDIA CUDA base image
├── BENCHMARK.md             # Full benchmark results
├── PROFILING.md             # ncu profiling results and analysis
├── DEVGUIDE.md              # Developer reference and cheat sheet
└── ParallelNotary.sln       # Visual Studio solution
```

---

## Requirements

- NVIDIA GPU with CUDA support (tested on Tesla T4, sm_75 and RTX 3060, sm_86)
- CUDA Toolkit 12.0+
- C++20 compiler (MSVC on Windows, GCC on Linux)
- CMake 3.18+ (Linux / Docker)
- Boost 1.91+ (Boost.JSON)
- GMP library (`libgmp-dev`)
- vcpkg (Windows, for dependency management)

---

## Build

### Windows (Visual Studio)

Open `ParallelNotary.sln` in Visual Studio 2022, select `x64 / Release`, and build the solution. Output lands in `x64/Release/`.

### Linux (CMake)

```bash
mkdir build && cd build
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CUDA_ARCHITECTURES="75;86" \
    -DBOOST_ROOT=/usr/local
cmake --build . --config Release -j$(nproc)
```

### Docker

```bash
# Build the image
docker build -t parallelnotary:latest .

# Run interactively
docker run --gpus all --privileged \
    --ulimit nofile=131072:131072 \
    -it --entrypoint /bin/bash \
    parallelnotary:latest
```

> For runs with 2M+ files, increase the ulimit: `--ulimit nofile=524288:524288`

---

## Run

### Sign files
```bash
# Windows
ParallelNotary.exe [config_dir]

# Linux / Docker
./ParallelNotary [config_dir]
```

### Verify files
```bash
# Windows
ParallelNotary.exe [config_dir] --verify

# Linux / Docker
./ParallelNotary [config_dir] --verify
```

### Configuration (`config.json`)
```json
{
    "file": { "max_file_size": 1024 },
    "batch": { "batch_size": 5000 },
    "gpu": { "threads_per_block": 32 },
    "paths": {
        "input_dir": "input",
        "output_dir": "output",
        "test_data_dir": "test_data"
    }
}
```

## Credits
[CGBN](https://github.com/NVlabs/CGBN) (CUDA Accelerated Multiple Precision Arithmetic) by NVIDIA Corporation, licensed under MIT. Used for big number arithmetic on the GPU.

SHA-256 GPU implementation based on code from [VanitySearch](https://github.com/JeanLucPons/VanitySearch) by Jean-Luc Pons, licensed under GPL-3.0.