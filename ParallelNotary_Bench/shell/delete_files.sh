#!/bin/bash

if [ -z "$1" ]; then
    echo "Usage: ./delete_files.sh <extension>"
    echo "Example: ./delete_files.sh txt"
    exit 1
fi

EXT=$1
DIR=$(pwd)
COUNT=$(find "$DIR" -maxdepth 1 -name "*.$EXT" | wc -l)

if [ "$COUNT" -eq 0 ]; then
    echo "No .$EXT files found in $DIR"
    exit 0
fi

echo "Directory: $DIR"
echo "Files to delete: $COUNT *.$EXT files"
read -p "Are you sure? (yes/no): " CONFIRM

if [ "$CONFIRM" != "yes" ]; then
    echo "Cancelled."
    exit 0
fi

find "$DIR" -maxdepth 1 -name "*.$EXT" -delete
echo "Done. Deleted $COUNT *.$EXT files from $DIR"