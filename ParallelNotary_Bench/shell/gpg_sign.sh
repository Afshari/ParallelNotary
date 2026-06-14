#!/bin/bash
# gpg_sign.sh - Sign all invoice .txt files in a directory using GPG (ECDSA secp256k1)
#
# Used for GPG baseline comparison benchmarks against ParallelNotary.
# Signs each file with a detached signature (.sig file alongside the original).
#
# Usage:
#   ./gpg_sign.sh <directory>
#
# Example:
#   ./gpg_sign.sh ../input
#
# Prerequisites:
#   - GPG key must be imported and the fingerprint updated in this script
#   - Input directory must contain invoice_*.txt files
#   - On AWS: GPG key fingerprint differs from local -- update KEY below
#
# Output:
#   Creates one .sig file per .txt file in the same directory
#   Prints progress every 10,000 files and total elapsed time

if [ -z "$1" ]; then
    echo ""
    echo "gpg_sign.sh -- sign all invoice .txt files in a directory using GPG"
    echo ""
    echo "Usage:"
    echo "  ./gpg_sign.sh <directory>"
    echo ""
    echo "Example:"
    echo "  ./gpg_sign.sh ../input"
    echo ""
    echo "Note: Update the KEY fingerprint in this script to match your GPG key."
    echo "      On AWS the fingerprint differs from local -- check with: gpg --list-keys"
    exit 1
fi

DIR=$1
KEY="9312F7153E487C447062DA1A109AD768B2E09DB2"

if [ ! -d "$DIR" ]; then
    echo "ERROR: Directory not found: $DIR"
    exit 1
fi

FILE_COUNT=$(find "$DIR" -maxdepth 1 -name "invoice_*.txt" | wc -l)
if [ "$FILE_COUNT" -eq 0 ]; then
    echo "ERROR: No invoice_*.txt files found in $DIR"
    exit 1
fi

echo "Signing $FILE_COUNT files in $DIR"
echo "Key: $KEY"
echo ""

start=$(date +%s)
count=0

for f in "$DIR"/invoice_*.txt; do
    gpg --batch --yes --no-tty -u "$KEY" --detach-sign "$f"
    count=$((count + 1))
    if [ $((count % 10000)) -eq 0 ]; then
        elapsed=$(( $(date +%s) - start ))
        echo "[$(date '+%H:%M:%S')] Signed $count / $FILE_COUNT files -- elapsed: ${elapsed}s"
    fi
done

end=$(date +%s)
echo ""
echo "Done. Signed $count files in $((end - start)) seconds."