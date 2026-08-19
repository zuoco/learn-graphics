#!/bin/bash
set -euo pipefail

# Resolve project root from the script's location.
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

JOBS="$(nproc 2>/dev/null || echo 4)"
MODE="${1:-renderer}"

cd "${PROJECT_ROOT}"

# Configure once if not already configured.
if [ ! -f "${PROJECT_ROOT}/build/CMakeCache.txt" ]; then
    echo "[run] Configuring project root..."
    cmake -B build -G Ninja -S .
fi

case "${MODE}" in
    all)
        echo "[run] Building softRenderer_11..."
        cmake --build build -j"${JOBS}" --target softRenderer_11
        echo "[run] Building testMatrix_11..."
        cmake --build build -j"${JOBS}" --target testMatrix_11
        echo "[run] Running testMatrix_11..."
        "${PROJECT_ROOT}/build/11-空间变换/testMatrix_11"
        echo "[run] Running softRenderer_11 (close the window to exit)..."
        "${PROJECT_ROOT}/build/11-空间变换/softRenderer_11"
        ;;
    test)
        echo "[run] Building testMatrix_11..."
        cmake --build build -j"${JOBS}" --target testMatrix_11
        echo "[run] Running testMatrix_11..."
        "${PROJECT_ROOT}/build/11-空间变换/testMatrix_11"
        ;;
    renderer)
        echo "[run] Building softRenderer_11..."
        cmake --build build -j"${JOBS}" --target softRenderer_11
        echo "[run] Running softRenderer_11 (close the window to exit)..."
        "${PROJECT_ROOT}/build/11-空间变换/softRenderer_11"
        ;;
    *)
        echo "Usage: $0 [renderer|test|all]"
        echo "  renderer - build and run renderer only (default)"
        echo "  test     - build and run matrix test only"
        echo "  all      - build and run both test and renderer"
        exit 1
        ;;
esac
