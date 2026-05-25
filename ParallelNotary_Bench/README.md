# ParallelNotary_Bench

Python benchmarking tool for ParallelNotary. Automates file generation, signing, verification, and result collection across multiple configurations.

---

## Project Structure

```
ParallelNotary_Bench/
├── benchmark/
│   └── runner.py            # Main benchmark runner
├── generate/
│   └── file_generator.py    # Generates test input files
├── profiler/
|   ├── run_ncu.py           # ncu kernel profiler
|   └── run_nsys.py          # placeholder
├── shell/
│   ├── gpg_sign.sh          # GPG signing script
│   ├── gpg_verify.sh        # GPG verification script
│   └── delete_files.sh      # Cleanup script
├── tests/                   # Unit tests (pytest)
├── utils/
│   ├── params_manager.py    # Manages benchmark parameters
│   └── config_manager.py    # Manages ParallelNotary config
├── benchmark_params.json    # Benchmark configuration
├── profiler_params.json     # Profiler configuration
└── requirements.txt         # Python dependencies
```

---

## Setup

### First time on a new machine

```bash
cd ParallelNotary_Bench
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
```

---

## Configuration

Edit `benchmark_params.json` before running:

```json
{
    "file_sizes_kb": [1],
    "file_counts": [100000, 200000],
    "batch_sizes": [5000],
    "threads_per_block": [32],
    "exe_path": "../x64/Release/ParallelNotary",
    "config_path": "../config.json",
    "input_dir": "../input",
    "output_dir": "../output",
    "staging_dir": "../staging",
    "results_file": "results.csv"
}
```

> **Note:** On Linux and Docker, `exe_path` must not include the `.exe` extension.

---

## Run

```bash
cd ParallelNotary_Bench
source .venv/bin/activate
python3 benchmark/runner.py
```

Results are saved to `results.csv` when the run completes.

---

## Run in Docker

```bash
# Start the container
docker run --gpus all --privileged \
    --ulimit nofile=131072:131072 \
    -it --entrypoint /bin/bash \
    parallelnotary:latest

# Inside the container
cd /app/ParallelNotary_Bench
vim benchmark_params.json      # edit file_counts and any other params
source .venv/bin/activate
python3 benchmark/runner.py
```

> For runs with 2M+ files, use `--ulimit nofile=524288:524288` when starting the container.

---

## Run Tests

```bash
cd ParallelNotary_Bench
source .venv/bin/activate
pytest tests/
```