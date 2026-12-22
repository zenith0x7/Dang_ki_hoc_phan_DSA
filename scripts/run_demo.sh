#!/usr/bin/env bash
set -euo pipefail

BIN="${1:-build/registration_cli}"
DATA_DIR="${2:-data/sample}"

if [[ ! -x "$BIN" && ! -x "${BIN}.exe" ]]; then
    echo "CLI binary not found: $BIN" >&2
    exit 1
fi

"$BIN" "$DATA_DIR" < scripts/demo_commands.txt
