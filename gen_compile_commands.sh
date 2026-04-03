#!/bin/bash
set -euo pipefail

if command -v bear >/dev/null 2>&1; then
    make clean
    bear -- make debug
    echo "--- compile_commands.json Generated ---"
else
    echo "'bear' not found"
fi
