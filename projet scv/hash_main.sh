#!/usr/bin/env bash
# -------------------------------------------------
# hash_main.sh – compute SHA-256 of main.c → file.tmp
# -------------------------------------------------

set -euo pipefail   # robust: exit on error, undefined var, pipeline fails

SOURCE="main.c"
DEST="file.tmp"

# Verify source exists
if [[ ! -f "$SOURCE" ]]; then
    echo "Error: $SOURCE not found" >&2
    exit 1
fi

# Compute hash, keep only first field, write to DEST
sha256sum "$SOURCE" | cut -d' ' -f1 > "$DEST"

# Show result (optional)
echo "Hash stored in $DEST:"
cat "$DEST"
