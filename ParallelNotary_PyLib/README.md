# ParallelNotary — Python Bindings (pybind11)

## Overview

`ParallelNotary_PyLib` exposes the core GPU operations of ParallelNotary as a
Python library via pybind11. Python can call SHA-256 hashing, ECDSA signing, and
ECDSA verification directly — no subprocess, no shell-out, no IPC. The GPU does
the heavy lifting; Python is just the interface.

---

## Requirements

- Python 3.10
- CUDA 12.x
- pybind11 3.0.4 (header-only, included in `inc/pybind11/`)

---

## Building

### Windows (Visual Studio 2022)

Open `ParallelNotary.sln` and build the `ParallelNotary_PyLib` project in Release
mode. Output lands in `x64/Release/parallelnotary.pyd`.

Copy `cudart64_12.dll` next to the `.pyd` file:

```powershell
copy "C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.5\bin\cudart64_12.dll" x64\Release\
```

### Linux / Docker

```bash
mkdir -p build && cd build
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CUDA_ARCHITECTURES=75 \
    -DBOOST_ROOT=/usr/local
cmake --build . --config Release -j$(nproc)
```

Output lands in `x64/Release/parallelnotary.so`.

---

## Usage

```python
import parallelnotary

# SHA-256 hash a single file
hash_hex = parallelnotary.hash_file(bytes(1024))

# SHA-256 hash a batch of files
hashes = parallelnotary.hash_batch([bytes(1024), bytes(512)], threads_per_block=32)

# ECDSA sign a single message
result = parallelnotary.sign_file(message_hex, privkey_hex, k_hex)
# result = {"r": "...", "s": "..."}

# ECDSA verify a single signature
valid = parallelnotary.verify_file(message_hex, r_hex, s_hex, pubkey_x_hex, pubkey_y_hex)
# valid = True / False

# ECDSA sign a batch
results = parallelnotary.sign_batch(messages, ks, privkey_hex, threads_per_block=32)
# results = [{"r": "...", "s": "..."}, ...]

# ECDSA verify a batch
results = parallelnotary.verify_batch(messages, rs, ss, pubkey_x_hex, pubkey_y_hex, threads_per_block=32)
# results = [True, True, ...]
```

---

## API Reference

### Hashing

| Function | Input | Output |
|---|---|---|
| `hash_file(data)` | `bytes` | `str` (hex, 64 chars) |
| `hash_batch(files, threads_per_block)` | `list[bytes]`, `int` | `list[str]` (hex) |

### Signing

| Function | Input | Output |
|---|---|---|
| `sign_file(message, privkey, k)` | hex strings | `dict` with `r`, `s` (hex) |
| `sign_batch(messages, ks, privkey, threads_per_block)` | `list[str]`, `list[str]`, `str`, `int` | `list[dict]` |

### Verification

| Function | Input | Output |
|---|---|---|
| `verify_file(message, r, s, pubkey_x, pubkey_y)` | hex strings | `bool` |
| `verify_batch(messages, rs, ss, pubkey_x, pubkey_y, threads_per_block)` | `list[str]`, ..., `int` | `list[bool]` |

---

## Notes

- All keys, signatures, and hashes are passed as 64-character hex strings
  representing 4 x `uint64_t` (256 bits total)
- `k` must be a unique random value per file for ECDSA security — reusing `k`
  across files will compromise the private key
- On Windows, `cudart64_12.dll` must be present alongside `parallelnotary.pyd`
  at import time — Python 3.8+ does not respect PATH for DLL loading