#!/bin/bash
set -euo pipefail

# Resolve project root from the script's location.
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

JOBS="$(nproc 2>/dev/null || echo 4)"

cd "${PROJECT_ROOT}"

# Configure once if not already configured.
if [ ! -f "${PROJECT_ROOT}/build/CMakeCache.txt" ]; then
    echo "[run] Configuring project root..."
    cmake -B build -G Ninja -S .
fi

echo "[run] Building softRenderer_13..."
cmake --build build -j"${JOBS}" --target softRenderer_13

echo "[run] Running softRenderer_13 (close the window to exit)..."
"${PROJECT_ROOT}/build/13-数据重构/softRenderer_13"
