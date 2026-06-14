import os
import sys
import json
import argparse
from pathlib import Path
from datetime import datetime, timedelta
import random

# --------------------------------------------------------------------------------
SCRIPT_NAME    = "file_generator.py"
SCRIPT_DESC    = "Generates random invoice text files for ParallelNotary benchmarks"
DEFAULT_PARAMS = "benchmark_params.json"

PARAMS_TEMPLATE = {
    "file_sizes_kb": "Size of each generated file in KB  [CRITICAL - must match config.json max_file_size / 1024]",
    "file_counts":   "Number of files to generate per run",
    "staging_dir":   "Output directory for generated files  [CRITICAL - must match benchmark_params.json staging_dir]",
}

PARAMS_EXAMPLE = {
    "file_sizes_kb": [1],
    "file_counts": [100000],
    "staging_dir": "../staging"
}

# --------------------------------------------------------------------------------
def print_list_params():
    print(f"\n{SCRIPT_NAME} -- parameter reference")
    print(f"Default params file: {DEFAULT_PARAMS} (one level up from this script)")
    print(f"Override with:       python generate/{SCRIPT_NAME} --params /path/to/custom.json\n")
    print("Parameters:")
    for k, v in PARAMS_TEMPLATE.items():
        print(f"  {k:<15} {v}")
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
            "  file_sizes_kb -- must match max_file_size in config.json (e.g. 1024 bytes = 1KB)\n"
            "  staging_dir   -- must match staging_dir in benchmark_params.json\n\n"
            "Can also be run directly with --count and --output:\n"
            "  python generate/file_generator.py --count 1000000 --output ../staging\n\n"
            f"Run 'python generate/{SCRIPT_NAME} --list-params' for full parameter reference."
        )
    )
    parser.add_argument(
        "--params", type=Path, default=None,
        help=f"Path to params JSON file (default: {DEFAULT_PARAMS} one level up from this script)"
    )
    parser.add_argument(
        "--list-params", action="store_true",
        help="Show all parameters with descriptions and example JSON, then exit"
    )
    parser.add_argument(
        "--count", type=int, default=None,
        help="Number of files to generate (overrides params file)"
    )
    parser.add_argument(
        "--output", type=Path, default=None,
        help="Output directory (overrides params file)"
    )
    parser.add_argument(
        "--size-kb", type=int, default=1,
        help="File size in KB (default: 1)"
    )
    return parser.parse_args()


# --------------------------------------------------------------------------------
def random_date():
    start = datetime(2023, 1, 1)
    end = datetime(2025, 12, 31)
    delta = end - start
    random_days = random.randint(0, delta.days)
    return (start + timedelta(days=random_days)).strftime("%Y-%m-%d")


def random_invoice(target_size_kb: int = 1):
    target_bytes = target_size_kb * 1024
    invoice_number = f"INV-{random.randint(10000, 99999)}"
    date = random_date()
    customer = random.choice([
        "Acme Corp", "Global Tech", "Northern Supplies",
        "Blue Ocean Ltd", "Summit Systems", "Nordic Traders"
    ])

    items = []
    while True:
        product = random.choice([
            "Widget A", "Gadget B", "Component C",
            "Module D", "Part E", "Unit F"
        ])
        quantity = random.randint(1, 100)
        price = round(random.uniform(10.0, 500.0), 2)
        total = round(quantity * price, 2)
        items.append(f"  {product} x{quantity} @ ${price:.2f} = ${total:.2f}")

        subtotal = round(sum(
            float(line.split("$")[-1]) for line in items), 2)
        tax = round(subtotal * 0.1, 2)
        grand_total = round(subtotal + tax, 2)

        lines = [
            f"Invoice Number: {invoice_number}",
            f"Date: {date}",
            f"Customer: {customer}",
            f"",
            f"Items:",
        ] + items + [
            f"",
            f"Subtotal: ${subtotal:.2f}",
            f"Tax (10%): ${tax:.2f}",
            f"Total: ${grand_total:.2f}",
        ]

        content = "\n".join(lines)
        if len(content.encode("utf-8")) >= target_bytes:
            break

    encoded = content.encode("utf-8")
    if len(encoded) > target_bytes:
        encoded = encoded[:target_bytes]
    return encoded.decode("utf-8", errors="ignore")


def generate_invoices(output_dir: str, count: int, file_size_kb: int = 1, start_index: int = 1):
    os.makedirs(output_dir, exist_ok=True)
    for i in range(start_index, start_index + count):
        content = random_invoice(file_size_kb)
        filename = os.path.join(output_dir, f"invoice_{i:06d}.txt")
        with open(filename, "w", newline='') as f:
            f.write(content)
    print(f"Generated {count} invoices ({file_size_kb}KB each) in '{output_dir}'")


# --------------------------------------------------------------------------------
if __name__ == "__main__":
    args = parse_args()

    if args.list_params:
        print_list_params()
        sys.exit(0)

    # direct CLI mode: --count and --output provided
    if args.count is not None and args.output is not None:
        print(f"[INFO] Generating {args.count} files ({args.size_kb}KB each) -> {args.output}")
        generate_invoices(str(args.output), args.count, args.size_kb)
        sys.exit(0)

    # params file mode
    script_dir    = Path(__file__).parent
    resolved_path = args.params if args.params else script_dir.parent / DEFAULT_PARAMS

    if not resolved_path.exists():
        print(f"ERROR: params file not found: {resolved_path}")
        print(f"Run 'python generate/{SCRIPT_NAME} --list-params' to see expected format.")
        sys.exit(1)

    print(f"[INFO] Using params: {resolved_path}")

    with open(resolved_path, "r") as f:
        params = json.load(f)

    base        = resolved_path.parent
    staging_dir = (base / params["staging_dir"]).resolve()
    file_sizes  = params["file_sizes_kb"]
    file_counts = params["file_counts"]

    for size_kb in file_sizes:
        count = max(file_counts)
        print(f"[INFO] Generating {count} files ({size_kb}KB each) -> {staging_dir}")
        generate_invoices(str(staging_dir), count, size_kb)