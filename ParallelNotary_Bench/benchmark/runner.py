import os
import sys
import time
import shutil
import subprocess
import csv
import json
import argparse
from pathlib import Path
from datetime import datetime

sys.path.insert(0, str(Path(__file__).parent.parent))

from utils.params_manager import ParamsManager
from utils.config_manager import ConfigManager
from generate.file_generator import generate_invoices

# ---------------------------------------------------------------------------
SCRIPT_NAME    = "runner.py"
SCRIPT_DESC    = "Runs ParallelNotary sign and verify benchmarks across multiple configurations"
DEFAULT_PARAMS = "benchmark_params.json"

PARAMS_TEMPLATE = {
    "file_sizes_kb":  "File size in KB for generated invoices",
    "file_counts":    "Number of files per benchmark run  [CRITICAL - determines run duration]",
    "batch_sizes":    "GPU batch sizes to sweep",
    "threads_per_block": "CUDA threads per block to sweep",
    "exe_path":       "Path to ParallelNotary executable  [CRITICAL - must exist before running]",
    "config_path":    "Path to config.json",
    "input_dir":      "Directory for input files",
    "output_dir":     "Directory for signed output files",
    "staging_dir":    "Directory for pre-generated staging files  [CRITICAL - must match file_counts]",
    "results_file":   "CSV file to write benchmark results to",
}

PARAMS_EXAMPLE = {
    "file_sizes_kb": [1],
    "file_counts": [100000, 500000, 1000000],
    "batch_sizes": [500, 2000, 5000],
    "threads_per_block": [32],
    "exe_path": "../x64/Release/ParallelNotary",
    "config_path": "../config.json",
    "input_dir": "../input",
    "output_dir": "../output",
    "staging_dir": "../staging",
    "results_file": "results.csv"
}

# ---------------------------------------------------------------------------
def print_list_params():
    print(f"\n{SCRIPT_NAME} -- parameter reference")
    print(f"Default params file: {DEFAULT_PARAMS} (same directory as script)")
    print(f"Override with:       python benchmark/{SCRIPT_NAME} --params /path/to/custom.json\n")
    print("Parameters:")
    for k, v in PARAMS_TEMPLATE.items():
        print(f"  {k:<20} {v}")
    print("\nExample config:")
    print(json.dumps(PARAMS_EXAMPLE, indent=4))

# ---------------------------------------------------------------------------
def parse_args():
    parser = argparse.ArgumentParser(
        prog=SCRIPT_NAME,
        description=SCRIPT_DESC,
        formatter_class=argparse.RawTextHelpFormatter,
        epilog=(
            "Critical params to check before running:\n"
            "  exe_path    -- ParallelNotary binary must exist at this path\n"
            "  file_counts -- larger counts mean much longer runs\n"
            "  staging_dir -- staging files are reused across runs; must match file_counts\n\n"
            f"Run 'python benchmark/{SCRIPT_NAME} --list-params' for full parameter reference."
        )
    )
    parser.add_argument(
        "--params", type=Path, default=None,
        help=f"Path to benchmark params JSON file (default: {DEFAULT_PARAMS} one level up from this script)"
    )
    parser.add_argument(
        "--list-params", action="store_true",
        help="Show all parameters with descriptions and example JSON, then exit"
    )
    return parser.parse_args()

# ---------------------------------------------------------------------------
def clear_dir(path: str):
    p = Path(path)
    if p.exists():
        shutil.rmtree(p)
    p.mkdir(parents=True, exist_ok=True)

DEBUG = True

def timed(label: str, func, *args, **kwargs):
    if DEBUG:
        start = time.time()
        result = func(*args, **kwargs)
        elapsed = time.time() - start
        print(f"[TIMER] [{datetime.now().strftime('%H:%M:%S')}] {label}: {elapsed:.3f}s")
        return result
    return func(*args, **kwargs)

def prepare_staging(staging_dir: str, max_count: int, file_size_kb: int):
    target_size = file_size_kb * 1024
    existing_files = sorted(Path(staging_dir).glob("invoice_*.txt"))
    existing_count = len(existing_files)

    if existing_count > 0:
        first_file_size = existing_files[0].stat().st_size
        wrong_size = first_file_size > target_size + 32 or first_file_size < target_size * 0.5
    else:
        wrong_size = False

    if existing_count > 0 and wrong_size:
        if DEBUG: print(f"[STAGING] Wrong file size (found {first_file_size}B, expected {target_size}B) -- clearing and regenerating...")
        clear_dir(staging_dir)
        generate_invoices(staging_dir, max_count, file_size_kb)
    elif existing_count >= max_count and not wrong_size:
        if DEBUG: print(f"[STAGING] Already have {existing_count} files at correct size -- skipping.")
    else:
        missing = max_count - existing_count
        if DEBUG: print(f"[STAGING] Have {existing_count}/{max_count} files -- generating {missing} more...")
        generate_invoices(staging_dir, missing, file_size_kb, start_index=existing_count + 1)

    if DEBUG: print(f"[STAGING] Ready: {max_count} files ({file_size_kb}KB each) in '{staging_dir}'")

def prepare_sign_run(staging_dir: str, input_dir: str, output_dir: str, count: int):
    Path(input_dir).mkdir(parents=True, exist_ok=True)
    Path(output_dir).mkdir(parents=True, exist_ok=True)
    clear_dir(output_dir)

    for f in Path(input_dir).iterdir():
        if f.suffixes != ['.txt']:
            f.unlink()

    staging_files = sorted(Path(staging_dir).glob("invoice_*.txt"))
    expected_size = staging_files[0].stat().st_size if staging_files else 0

    input_files = sorted(Path(input_dir).glob("invoice_*.txt"))
    input_count = len(input_files)

    wrong_size = False
    if input_count > 0:
        input_size = input_files[0].stat().st_size
        wrong_size = abs(input_size - expected_size) > 32

    if wrong_size:
        if DEBUG: print(f"[SIGN PREP] Wrong file size in input -- clearing...")
        clear_dir(input_dir)
        input_files = []
        input_count = 0

    if input_count > count:
        if DEBUG: print(f"[SIGN PREP] Too many files ({input_count}) -- removing extras...")
        for f in input_files[count:]:
            f.unlink()
        input_count = count

    if input_count < count:
        missing = count - input_count
        if DEBUG: print(f"[SIGN PREP] Copying {missing} missing files from staging...")
        files_to_copy = staging_files[input_count:input_count + missing]
        for f in files_to_copy:
            shutil.copy(f, input_dir)

    if DEBUG: print(f"[SIGN PREP] [{datetime.now().strftime('%H:%M:%S')}] Ready: {count} files in input_dir")

def prepare_verify_run(output_dir: str, count: int):
    signed_files = sorted(Path(output_dir).glob("invoice_*.txt.signed"))
    if len(signed_files) < count:
        raise RuntimeError(
            f"Not enough signed files: expected {count}, got {len(signed_files)}"
        )

def run_exe(exe_path: str, config_path: str, verify: bool = False) -> float:
    cmd = [exe_path, str(Path(config_path).parent)]
    if verify:
        cmd.append("--verify")
    start = time.time()
    result = subprocess.run(cmd, capture_output=True, text=True)
    elapsed = time.time() - start
    if result.returncode != 0:
        raise RuntimeError(f"ParallelNotary failed:\n{result.stderr}")
    return elapsed

def validate_sign(output_dir: str, expected_count: int):
    signed_files = list(Path(output_dir).glob("invoice_*.txt.signed"))
    if len(signed_files) != expected_count:
        raise RuntimeError(
            f"Signing validation failed: expected {expected_count} signed files, "
            f"got {len(signed_files)}"
        )
    if DEBUG: print(f"[VALIDATE] [{datetime.now().strftime('%H:%M:%S')}] Signing OK: {expected_count} signed files verified")

def validate_verify(output_dir: str):
    report_path = Path(output_dir) / "report.csv"
    if not report_path.exists():
        raise RuntimeError("Verification validation failed: report.csv not found")
    with open(report_path, "r") as f:
        reader = csv.DictReader(f)
        for row in reader:
            if row["status"].strip().lower() != "pass":
                raise RuntimeError(
                    f"Verification failed for file: {row['filename']}"
                )
    if DEBUG: print(f"[VALIDATE] [{datetime.now().strftime('%H:%M:%S')}] Verification OK: all files passed")

def apply_config(config: ConfigManager, batch_size: int, threads: int, input_dir: str, output_dir: str):
    config.snapshot()
    config.set_batch_size(batch_size)
    config.set_threads_per_block(threads)
    config.set_input_dir(str(Path(input_dir).resolve()))
    config.set_output_dir(str(Path(output_dir).resolve()))

def write_results(results: list, results_file: str):
    with open(results_file, "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=[
            "file_count", "file_size_kb", "batch_size",
            "threads_per_block", "sign_time_sec", "verify_time_sec"
        ])
        writer.writeheader()
        writer.writerows(results)
    print(f"\nDone! Results saved to {results_file}")

# ---------------------------------------------------------------------------
def run_benchmarks(params_path: Path = None):
    script_dir = Path(__file__).parent.parent
    resolved_path = params_path if params_path else script_dir / DEFAULT_PARAMS
    params_base = resolved_path.parent

    print(f"[INFO] Using params: {resolved_path}")

    params = ParamsManager(str(resolved_path), params_base)
    params.load()
    config = ConfigManager(params.get_config_path())
    results = []

    for file_size_kb in params.get_file_sizes():
        print(f"\n--- File size: {file_size_kb}KB ---")
        prepare_staging(
            params.get_staging_dir(),
            max(params.get_file_counts()),
            file_size_kb
        )

        for file_count in params.get_file_counts():
            for batch_size in params.get_batch_sizes():
                for threads in params.get_threads_per_block():
                    print(f"Running: files={file_count}, batch={batch_size}, threads={threads}")

                    prepare_sign_run(
                        params.get_staging_dir(),
                        params.get_input_dir(),
                        params.get_output_dir(),
                        file_count
                    )
                    apply_config(config, batch_size, threads, params.get_input_dir(), params.get_output_dir())
                    sign_time = timed("sign", run_exe, params.get_exe_path(), params.get_config_path())
                    config.restore()
                    validate_sign(params.get_output_dir(), file_count)

                    prepare_verify_run(params.get_output_dir(), file_count)
                    apply_config(config, batch_size, threads, params.get_input_dir(), params.get_output_dir())
                    verify_time = timed("verify", run_exe, params.get_exe_path(), params.get_config_path(), verify=True)
                    config.restore()
                    validate_verify(params.get_output_dir())

                    results.append({
                        "file_count": file_count,
                        "file_size_kb": file_size_kb,
                        "batch_size": batch_size,
                        "threads_per_block": threads,
                        "sign_time_sec": round(sign_time, 3),
                        "verify_time_sec": round(verify_time, 3)
                    })

    write_results(results, str(bench_dir / params.get_results_file()))

# ---------------------------------------------------------------------------
if __name__ == "__main__":
    args = parse_args()

    if args.list_params:
        print_list_params()
        sys.exit(0)

    run_benchmarks(params_path=args.params)