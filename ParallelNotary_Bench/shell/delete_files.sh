#!/bin/bash
# delete_files.sh - Delete all files with a given extension from the current directory
#
# Usage:
#   cd /path/to/target/directory
#   /path/to/delete_files.sh <extension>
#
# Example:
#   cd ../input
#   ../ParallelNotary_Bench/shell/delete_files.sh txt
#
# WARNING:
#   - Deletes files from the CURRENT WORKING DIRECTORY, not the script directory
#   - Only deletes files at the top level (not recursive)
#   - Always prompts for confirmation before deleting
#   - Cannot be undone

if [ -z "$1" ]; then
    echo ""
    echo "delete_files.sh -- delete all files with a given extension from the current directory"
    echo ""
    echo "Usage:"
    echo "  cd /path/to/target/directory"
    echo "  /path/to/delete_files.sh <extension>"
    echo ""
    echo "Examples:"
    echo "  cd ../input && ../ParallelNotary_Bench/shell/delete_files.sh txt"
    echo "  cd ../output && ../ParallelNotary_Bench/shell/delete_files.sh signed"
    echo "  cd ../staging && ../ParallelNotary_Bench/shell/delete_files.sh txt"
    echo ""
    echo "WARNING: Deletes from current directory. Always prompts before deleting."
    exit 1
fi

EXT=$1
DIR=$(pwd)
COUNT=$(find "$DIR" -maxdepth 1 -name "*.$EXT" | wc -l)

if [ "$COUNT" -eq 0 ]; then
    echo "No .$EXT files found in $DIR"
    exit 0
fi

echo ""
echo "WARNING: This will permanently delete $COUNT .$EXT files."
echo "Directory: $DIR"
echo ""
read -p "Type 'yes' to confirm: " CONFIRM

if [ "$CONFIRM" != "yes" ]; then
    echo "Cancelled."
    exit 0
fi

find "$DIR" -maxdepth 1 -name "*.$EXT" -delete
echo "Done. Deleted $COUNT .$EXT files from $DIR"