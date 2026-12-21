#!/usr/bin/env bash
set -euo pipefail

BIN="${1:-build/registration_cli}"
DATA_DIR="${2:-data/sample}"

OUTPUT=$("$BIN" "$DATA_DIR" < scripts/demo_commands.txt)
echo "$OUTPUT"

for token in \
    "[FOUND]" \
    "[OK]" \
    "[RANK]" \
    "[LEFT_WAITLIST]" \
    "[TRANSFERRED]" \
    "[ENROLLED_SPECIAL]" \
    "[CAPACITY_UPDATED]" \
    "[CLASS_CREATED]"; do
    if ! grep -Fq "$token" <<< "$OUTPUT"; then
        echo "CLI smoke test failed: missing expected token '$token'" >&2
        exit 1
    fi
done

echo "[cli_smoke] All expected CLI markers verified!"
