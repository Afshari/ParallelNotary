#!/bin/bash
# gpg_verify.sh - Verify GPG signatures for all invoice files in a directory
#
# Used for GPG baseline comparison benchmarks against ParallelNotary.
# Verifies each .sig file against its corresponding .txt file.
#
# Usage:
#   ./gpg_verify.sh <directory>
#
# Example:
#   ./gpg_verify.sh ../input
#
# Prerequisites:
#   - GPG signing must have been run first (gpg_sign.sh)
#   - Directory must contain both invoice_*.txt and invoice_*.txt.sig files
#
# Output:
#   Prints progress every 10,000 files
#   Prints total elapsed time and number of failed verifications

if [ -z "$1" ]; then
    echo ""
    echo "gpg_verify.sh -- verify GPG signatures for all invoice files in a directory"
    echo ""
    echo "Usage:"
    echo "  ./gpg_verify.sh <directory>"
    echo ""
    echo "Example:"
    echo "  ./gpg_verify.sh ../input"
    echo ""
    echo "Note: Run gpg_sign.sh first to generate .sig files."
    exit 1
fi

DIR=$1

if [ ! -d "$DIR" ]; then
    echo "ERROR: Directory not found: $DIR"
    exit 1
fi

FILE_COUNT=$(find "$DIR" -maxdepth 1 -name "invoice_*.txt.sig" | wc -l)
if [ "$FILE_COUNT" -eq 0 ]; then
    echo "ERROR: No invoice_*.txt.sig files found in $DIR"
    echo "       Run gpg_sign.sh first."
    exit 1
fi

echo "Verifying $FILE_COUNT signatures in $DIR"
echo ""

start=$(date +%s)
count=0
failed=0

for f in "$DIR"/invoice_*.txt.sig; do
    original="${f%.sig}"
    if ! gpg --batch --yes --no-tty --verify "$f" "$original" 2>/dev/null; then
        failed=$((failed + 1))
    fi
    count=$((count + 1))
    if [ $((count % 10000)) -eq 0 ]; then
        elapsed=$(( $(date +%s) - start ))
        echo "[$(date '+%H:%M:%S')] Verified $count / $FILE_COUNT files -- elapsed: ${elapsed}s -- failed: $failed"
    fi
done

end=$(date +%s)
echo ""
echo "Done. Verified $count files in $((end - start)) seconds."
echo "Result: $failed failed / $count total"