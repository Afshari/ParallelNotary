#!/bin/bash

if [ -z "$1" ]; then
    echo "Usage: ./gpg_sign.sh <directory>"
    exit 1
fi

DIR=$1
KEY="9312F7153E487C447062DA1A109AD768B2E09DB2"

start=$(date +%s)
count=0

for f in "$DIR"/invoice_*.txt; do
    gpg --batch --yes --no-tty -u "$KEY" --detach-sign "$f"
    count=$((count + 1))
    if [ $((count % 10000)) -eq 0 ]; then
        elapsed=$(( $(date +%s) - start ))
        echo "[$(date '+%H:%M:%S')] Signed $count files — elapsed: ${elapsed}s"
    fi
done

end=$(date +%s)
echo "Total time: $((end - start)) seconds"