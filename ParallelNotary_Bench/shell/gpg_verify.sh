#!/bin/bash

if [ -z "$1" ]; then
    echo "Usage: ./gpg_verify.sh <directory>"
    exit 1
fi

DIR=$1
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
        echo "[$(date '+%H:%M:%S')] Verified $count files — elapsed: ${elapsed}s — failed: $failed"
    fi
done

end=$(date +%s)
echo "Total time: $((end - start)) seconds"
echo "Failed: $failed / $count"