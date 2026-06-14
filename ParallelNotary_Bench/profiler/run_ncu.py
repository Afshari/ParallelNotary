import csv
import json
import argparse
import subprocess
import sys
from datetime import datetime
from pathlib import Path

# ParallelNotary_Bench - ncu profiling runner
# Sweeps thread_block_size x batch_size
# Collects per-kernel metrics: compute throughput, memory bandwidth, roofline
# mode: "sign" or "verify"

# --------------------------------------------------------------------------------
SCRIPT_NAME    = "run_ncu.py"
SCRIPT_DESC    = "Runs ncu kernel profiler sweep across thread block sizes and batch sizes"
DEFAULT_PARAMS = "profiler_params.json"

PARAMS_TEMPLATE = {
    "executable":          "Path to ParallelNotary executable  [CRITICAL - must exist before running]",
    "config_file":         "Path to config.json",
    "results_dir":         "Directory to write CSV results",
    "mode":                "Profiling mode: 'sign' or 'verify'  [CRITICAL - determines which pipeline is profiled]",
    "ncu.output_dir":      "Directory to write .ncu-rep report files",
    "ncu.metrics":         "List of ncu metric names to collect",
    "ncu.extra_args":      "Extra arguments passed to ncu (e.g. --target-processes all --launch-count 10)",
    "sweep.thread_block_sizes": "List of thread block sizes to sweep",
    "sweep.batch_sizes":   "List of batch sizes to sweep  [CRITICAL - larger batches = higher GPU utilization]",
}

PARAMS_EXAMPLE = {
    "executable": "../x64/Release/ParallelNotary",
    "config_file": "../config.json",
    "results_dir": "results/ncu",
    "ncu": {
        "output_dir": "results/ncu",
        "metrics": [
            "sm__throughput.avg.pct_of_peak_sustained_elapsed",
            "l1tex__throughput.avg.pct_of_peak_sustained_elapsed",
            "lts__throughput.avg.pct_of_peak_sustained_elapsed",
            "gpu__dram_throughput.avg.pct_of_peak_sustained_elapsed"
        ],
        "extra_args": "--target-processes all --launch-count 10"
    },
    "sweep": {
        "thread_block_sizes": [32, 128],
        "batch_sizes": [500, 2000, 5000]
    },
    "mode": "sign"
}


# --------------------------------------------------------------------------------
def print_list_params():
    print(f"\n{SCRIPT_NAME} -- parameter reference")
    print(f"Default params file: {DEFAULT_PARAMS} (two levels up from this script)")
    print(f"Override with:       python profiler/{SCRIPT_NAME} --params /path/to/custom.json\n")
    print("Parameters:")
    for k, v in PARAMS_TEMPLATE.items():
        print(f"  {k:<30} {v}")
    print("\nExample config:")
    print(json.dumps(PARAMS_EXAMPLE, indent=4))


# --------------------------------------------------------------------------------
def parse_args():
    parser = argparse.ArgumentParser(
        prog=SCRIPT_NAME,
        description=SCRIPT_DESC,
        formatter_class=argparse.RawTextHelpFormatter,
        epilog=(
            "Critical params to check before running:\n"
            "  executable        -- ParallelNotary binary must exist at this path\n"
            "  mode              -- 'sign' or 'verify'; input/output files must exist first\n"
            "  sweep.batch_sizes -- larger batches give higher SM% readings\n\n"
            "Note: input files must already exist before running.\n"
            "      Run benchmark/runner.py first to generate and sign files.\n\n"
            f"Run 'python profiler/{SCRIPT_NAME} --list-params' for full parameter reference."
        )
    )
    parser.add_argument(
        "--params", type=Path, default=None,
        help=f"Path to profiler params JSON file (default: {DEFAULT_PARAMS} two levels up from this script)"
    )
    parser.add_argument(
        "--list-params", action="store_true",
        help="Show all parameters with descriptions and example JSON, then exit"
    )
    return parser.parse_args()


# --------------------------------------------------------------------------------
def load_params(params_path: Path) -> dict:
    if not params_path.exists():
        print(f"ERROR: {params_path} not found")
        print(f"Run 'python profiler/{SCRIPT_NAME} --list-params' to see expected format.")
        sys.exit(1)
    with open(params_path, "r") as f:
        return json.load(f)


# --------------------------------------------------------------------------------
def resolve_path(base: Path, rel_path: str) -> Path:
    p = Path(rel_path)
    if p.is_absolute():
        return p
    return (base / p).resolve()


# --------------------------------------------------------------------------------
def update_config(config_path: Path, threads_per_block: int, batch_size: int) -> None:
    with open(config_path, "r") as f:
        config = json.load(f)
    config["gpu"]["threads_per_block"] = threads_per_block
    config["batch"]["batch_size"]      = batch_size
    with open(config_path, "w") as f:
        json.dump(config, f, indent=4)


# --------------------------------------------------------------------------------
def run_ncu(
    ncu_output_path: Path,
    executable: Path,
    config_dir: Path,
    metrics: list,
    extra_args: str,
    mode: str
) -> subprocess.CompletedProcess:
    metrics_str = ",".join(metrics)
    app_args = [str(config_dir)]
    if mode == "verify":
        app_args.append("--verify")
    cmd = [
        "ncu",
        "-o", str(ncu_output_path),
        "--force-overwrite",
        "--metrics", metrics_str,
    ] + extra_args.split() + [
        str(executable)
    ] + app_args
    print(f"  Running: {' '.join(cmd)}")
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)


# --------------------------------------------------------------------------------
def parse_ncu_metrics(report_path: Path, metrics: list) -> dict:
    results = {m: -1.0 for m in metrics}
    cmd = ["ncu", "--import", str(report_path), "--print-summary", "per-kernel"]
    result = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)

    for line in result.stdout.splitlines():
        for metric in metrics:
            if metric in line:
                parts = line.split()
                try:
                    results[metric] = float(parts[-1])
                except (ValueError, IndexError):
                    continue
    return results


# --------------------------------------------------------------------------------
def main():
    args = parse_args()

    if args.list_params:
        print_list_params()
        sys.exit(0)

    script_dir    = Path(__file__).parent
    params_base   = script_dir.parent
    resolved_path = args.params if args.params else params_base / DEFAULT_PARAMS

    print(f"[INFO] Using params: {resolved_path}")

    params = load_params(resolved_path)
    base   = resolved_path.parent

    executable   = resolve_path(base, params["executable"])
    config_path  = resolve_path(base, params["config_file"])
    config_dir   = config_path.parent
    results_dir  = resolve_path(base, params["results_dir"])
    ncu_out_dir  = resolve_path(base, params["ncu"]["output_dir"])
    metrics      = params["ncu"]["metrics"]
    extra_args   = params["ncu"]["extra_args"]

    sweep              = params["sweep"]
    thread_block_sizes = sweep["thread_block_sizes"]
    batch_sizes        = sweep["batch_sizes"]
    mode               = params.get("mode", "sign")

    if not executable.exists():
        print(f"ERROR: executable not found: {executable}")
        sys.exit(1)

    results_dir.mkdir(parents=True, exist_ok=True)
    ncu_out_dir.mkdir(parents=True, exist_ok=True)

    timestamp  = datetime.now().strftime("%Y%m%d_%H%M%S")
    csv_path   = results_dir / f"ncu_{mode}_{timestamp}.csv"
    total_runs = len(thread_block_sizes) * len(batch_sizes)
    run_index  = 0

    metric_short_names = [m.replace(".", "_") for m in metrics]

    print(f"ParallelNotary ncu profiling sweep -- mode: {mode}")
    print(f"Total runs: {total_runs}")
    print(f"Results:    {csv_path}")
    print()

    with open(csv_path, "w", newline="") as csv_file:
        writer = csv.writer(csv_file)
        writer.writerow([
            "run", "mode", "threads_per_block", "batch_size",
            *metric_short_names, "ncu_report", "status", "bound"
        ])

        for threads in thread_block_sizes:
            for batch in batch_sizes:
                run_index += 1
                print(f"[{run_index}/{total_runs}] mode={mode} threads={threads} batch={batch}")

                update_config(config_path, threads, batch)

                ncu_report = ncu_out_dir / f"ncu_{mode}_t{threads}_b{batch}"
                result     = run_ncu(ncu_report, executable, config_dir, metrics, extra_args, mode)
                status     = "ok" if result.returncode == 0 else "failed"

                report_file   = Path(str(ncu_report) + ".ncu-rep")
                metric_values = parse_ncu_metrics(report_file, metrics)

                sm_pct   = metric_values.get(metrics[0], -1.0)
                dram_pct = metric_values.get(metrics[3], -1.0)
                if sm_pct >= 0 and dram_pct >= 0:
                    bound = "compute" if sm_pct > dram_pct else "memory"
                else:
                    bound = "unknown"

                row = [
                    run_index, mode, threads, batch,
                    *[f"{metric_values[m]:.2f}" for m in metrics],
                    str(ncu_report) + ".ncu-rep", status, bound
                ]
                writer.writerow(row)
                csv_file.flush()

                if result.returncode != 0:
                    print(f"  WARNING: run failed (exit code {result.returncode})")
                    print(f"  stdout: {result.stdout[:200] if result.stdout else ''}")

                print(f"  SM={sm_pct:.1f}% DRAM={dram_pct:.1f}% bound={bound} status={status}")
                print()

    print(f"Sweep complete. Results saved to: {csv_path}")


# --------------------------------------------------------------------------------
if __name__ == "__main__":
    main()