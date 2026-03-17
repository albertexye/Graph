#!/bin/bash
set -euo pipefail

if [[ "$1" == "debug" ]]; then
    echo "--- Compiling Project ---"
    make debug -j
    echo "--- Running Project ---"
    ./build/debug/main "${@:2}"
elif [[ "$1" == "release" ]]; then
    echo "--- Compiling Project ---"
    make release -j
    echo "--- Running Project ---"
    ./build/release/main "${@:2}"
elif [[ "$1" == "clean" ]]; then
    make clean
    echo "--- Build Cleared ---"
elif [[ "$1" == "command_gen" ]]; then
    if command -v bear >/dev/null 2>&1; then
        make clean
        bear -- make debug
        echo "--- compile_commands.json Generated ---"
    else
        echo "'bear' not found"
    fi
else
    echo "unknown command '$1'"
fi
