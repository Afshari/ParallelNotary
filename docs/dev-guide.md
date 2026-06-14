# ParallelNotary -- Developer Guide

## Contents

- [ParallelNotary -- Developer Guide](#parallelnotary----developer-guide)
  - [Contents](#contents)
  - [Build](#build)
    - [Windows (Visual Studio 2022)](#windows-visual-studio-2022)
    - [Linux / Docker](#linux--docker)
  - [Run](#run)
    - [Interactive mode](#interactive-mode)
    - [Sign files](#sign-files)
    - [Verify files](#verify-files)
  - [Tests](#tests)
  - [Benchmark](#benchmark)
  - [Profiling](#profiling)
    - [ncu profiling](#ncu-profiling)
    - [nsys profiling](#nsys-profiling)
  - [Docker reference](#docker-reference)
  - [AWS (g4dn.xlarge, Tesla T4)](#aws-g4dnxlarge-tesla-t4)
  - [Git](#git)
    - [Branch strategy](#branch-strategy)

---

## Build

### Windows (Visual Studio 2022)

Open `ParallelNotary.sln` and build in `Release x64`. Output lands in `x64/Release/`.

### Linux / Docker

Build the Docker image:
```bash
docker compose build
```

Rebuild after code changes:
```bash
docker compose build --no-cache
```

---

## Run

### Interactive mode
```bash
docker compose run parallelnotary
```

### Sign files
```bash
# Windows
ParallelNotary.exe [config_dir]

# Linux / Docker (interactive shell)
./ParallelNotary [config_dir]

# Linux / Docker (via compose)
docker compose --profile sign run sign
```

### Verify files
```bash
# Windows
ParallelNotary.exe [config_dir] --verify

# Linux / Docker (interactive shell)
./ParallelNotary [config_dir] --verify

# Linux / Docker (via compose)
docker compose --profile verify run verify
```

> `[config_dir]` is the path to the directory containing `config.json` and `keys.json`.
> Defaults to the current directory if not specified.

---

## Tests

Run all unit tests:
```bash
docker compose --profile test run tests
```

Run tests manually (inside interactive container):
```bash
/app/x64/Release/ParallelNotary_Tests
```

167 tests across 31 test suites. All passing on Windows and Linux.

---

## Benchmark

Edit `ParallelNotary_Bench/benchmark_params.json` before running:
```json
{
    "file_counts": [100000, 500000, 1000000],
    "batch_sizes": [5000],
    "threads_per_block": [32]
}
```

Run benchmark:
```bash
docker compose --profile bench run bench
```

Or manually inside interactive container:
```bash
cd /app/ParallelNotary_Bench
source .venv/bin/activate
python3 benchmark/runner.py
```

Results saved to `ParallelNotary_Bench/results.csv`.

> For runs with 2M+ files, increase ulimit in `docker-compose.yml`:
> set `soft` and `hard` under the `bench` service to `524288`.

See [benchmark.md](benchmark.md) for full results.

---

## Profiling

### ncu profiling

Edit `ParallelNotary_Bench/profiler_params.json`:
```json
{
    "mode": "sign",
    "sweep": {
        "thread_block_sizes": [32, 128],
        "batch_sizes": [500, 2000, 5000]
    }
}
```

Run ncu profiler (requires privileged container):
```bash
docker compose run --privileged parallelnotary
# inside container:
cd /app/ParallelNotary_Bench
source .venv/bin/activate
python3 profiler/run_ncu.py
```

Switch to verify mode by setting `"mode": "verify"` in `profiler_params.json`.

### nsys profiling
Coming soon -- `run_nsys.py` is planned.

See [profiling.md](profiling.md) for full results and analysis.

---

## Docker reference

Start interactive shell:
```bash
docker compose run parallelnotary
```

Run unit tests:
```bash
docker compose --profile test run tests
```

Run benchmark:
```bash
docker compose --profile bench run bench
```

Sign files:
```bash
docker compose --profile sign run sign
```

Verify files:
```bash
docker compose --profile verify run verify
```

Stop all services:
```bash
docker compose down
```

Clean up containers, networks, dangling images:
```bash
docker system prune -f
```

Remove image:
```bash
docker rmi parallelnotary:latest
```

List running containers:
```bash
docker ps
```

List all containers including stopped:
```bash
docker ps -a
```

Remove all stopped containers:
```bash
docker container prune -f
```

---

## AWS (g4dn.xlarge, Tesla T4)

SSH into instance:
```bash
ssh ubuntu@<aws-ip>
```

Pull latest code:
```bash
cd ~/ParallelNotary
git pull origin main
```

Build and run on AWS:
```bash
docker compose build
docker compose run parallelnotary
```

Check GPU status:
```bash
nvidia-smi
```

Check disk space:
```bash
df -h
```

Set ulimit for large runs (500k+ files):
```bash
ulimit -n 131072
```

First-time AWS setup:
```bash
chmod +x scripts/setup_aws.sh && ./scripts/setup_aws.sh
```

---

## Git

`config.json` is tracked but local changes are ignored:
```bash
git update-index --skip-worktree config.json
```

Re-apply after cloning:
```bash
git update-index --skip-worktree config.json
```

### Branch strategy
- `main` -- stable, all work merged here
- `feature/*` -- new features
- `refactor/*` -- refactoring and code quality
- `polish/*` -- documentation and project structure