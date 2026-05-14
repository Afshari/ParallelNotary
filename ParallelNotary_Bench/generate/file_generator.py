import os
import random
from pathlib import Path
from datetime import datetime, timedelta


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

    # Truncate to exact target size
    encoded = content.encode("utf-8")
    if len(encoded) > target_bytes:
        encoded = encoded[:target_bytes]
    return encoded.decode("utf-8", errors="ignore")


def generate_invoices(output_dir: str, count: int, file_size_kb: int = 1, start_index: int = 1):
    os.makedirs(output_dir, exist_ok=True)
    for i in range(start_index, start_index + count):
        content = random_invoice(file_size_kb)
        filename = os.path.join(output_dir, f"invoice_{i:04d}.txt")
        with open(filename, "w", newline='') as f:
            f.write(content)
    print(f"Generated {count} invoices ({file_size_kb}KB each) in '{output_dir}'")


if __name__ == "__main__":
    generate_invoices("input", 1000, file_size_kb=1)