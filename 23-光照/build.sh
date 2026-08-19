#!/usr/bin/env bash

rm -rf build/*

set -e

# ============================================================
# 项目根目录
# ============================================================

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${PROJECT_ROOT}/build"

# ============================================================
# 构建配置
# ============================================================

BUILD_TYPE="Debug"

# ============================================================
# 编译器
# ============================================================

export CC=clang
export CXX=clang++

# ============================================================
# 检查工具
# ============================================================

command -v cmake >/dev/null 2>&1 || {
    echo "错误: 未找到 cmake"
    exit 1
}

command -v ninja >/dev/null 2>&1 || {
    echo "错误: 未找到 ninja"
    exit 1
}

command -v clang >/dev/null 2>&1 || {
    echo "错误: 未找到 clang"
    exit 1
}

command -v clang++ >/dev/null 2>&1 || {
    echo "错误: 未找到 clang++"
    exit 1
}

# ============================================================
# 检查已有 Build Directory
# ============================================================

if [[ -f "${BUILD_DIR}/CMakeCache.txt" ]]; then

    CURRENT_GENERATOR="$(
        grep '^CMAKE_GENERATOR:INTERNAL=' \
        "${BUILD_DIR}/CMakeCache.txt" \
        | cut -d'=' -f2-
    )"

    CURRENT_COMPILER="$(
        grep '^CMAKE_CXX_COMPILER:FILEPATH=' \
        "${BUILD_DIR}/CMakeCache.txt" \
        | cut -d'=' -f2-
    )"

    echo
    echo "========================================"
    echo " Existing Build Configuration"
    echo "========================================"

    echo "Generator : ${CURRENT_GENERATOR}"
    echo "C++       : ${CURRENT_COMPILER}"

    # 如果不是 Ninja，则清理 build
    if [[ "${CURRENT_GENERATOR}" != "Ninja" ]]; then
        echo
        echo "检测到旧 Build 使用的不是 Ninja。"
        echo "清理旧的 CMake 配置..."

        rm -rf "${BUILD_DIR}"
        mkdir -p "${BUILD_DIR}"
    fi
fi

# ============================================================
# CMake Configure
# ============================================================

echo
echo "========================================"
echo " CMake Configure"
echo "========================================"

cmake \
    -S "${PROJECT_ROOT}" \
    -B "${BUILD_DIR}" \
    -G Ninja \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DCMAKE_C_COMPILER=clang \
    -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

# ============================================================
# Build
# ============================================================

echo
echo "========================================"
echo " Ninja Build"
echo "========================================"

cmake \
    --build "${BUILD_DIR}" \
    --parallel

# ============================================================
# clangd compilation database
# ============================================================

if [[ -f "${BUILD_DIR}/compile_commands.json" ]]; then

    echo
    echo "========================================"
    echo " clangd"
    echo "========================================"

    echo "compile_commands.json:"
    echo "  ${BUILD_DIR}/compile_commands.json"

else

    echo
    echo "错误: 没有生成 compile_commands.json"
    exit 1

fi

# ============================================================
# Install
# ============================================================

echo
echo "========================================"
echo " CMake Install"
echo "========================================"

cmake --install "${BUILD_DIR}" --prefix "${BUILD_DIR}/install"

# ============================================================
# Run
# ============================================================

echo
echo "========================================"
echo " Run (installed)"
echo "========================================"

"${BUILD_DIR}/install/bin/softRenderer_23"
