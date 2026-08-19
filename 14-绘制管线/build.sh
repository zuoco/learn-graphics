#!/bin/bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# ── 项目根目录 (slint/ 所在位置) ──────────────────────────────
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
SLINT_DIR="${PROJECT_ROOT}/slint/lib/cmake/Slint"
SLINT_COMPILER="${PROJECT_ROOT}/slint/bin/slint-compiler"

if [[ ! -d "$SLINT_DIR" ]]; then
    echo "错误: 找不到 Slint SDK: $SLINT_DIR"
    echo "请确保项目根目录下 slint/ 目录存在"
    exit 1
fi

# ── 参数 ──────────────────────────────────────────────────────
CLEAN=false
RUN=true
JOBS=$(nproc 2>/dev/null || echo 4)
BUILD_TYPE="Release"

while [[ $# -gt 0 ]]; do
    case "$1" in
        -c|--clean)     CLEAN=true;          shift ;;
        -n|--no-run)    RUN=false;           shift ;;
        -d|--debug)     BUILD_TYPE="Debug";  shift ;;
        -j|--jobs)      JOBS="$2";           shift 2 ;;
        -h|--help)
            echo "用法: ./build.sh [选项]"
            echo "  默认行为: 配置 + 编译 + 运行"
            echo "  -c, --clean    清理 build/ 后重新编译运行"
            echo "  -n, --no-run   仅编译，不运行"
            echo "  -d, --debug    Debug 构建"
            echo "  -j, --jobs N   并行任务数 (默认: $JOBS)"
            exit 0 ;;
        *) echo "未知选项: $1"; exit 1 ;;
    esac
done

# ── 清理 ──────────────────────────────────────────────────────
if $CLEAN; then
    echo "清理 build/ ..."
    rm -rf build
    echo "完成"
    $RUN || exit 0
fi

# ── 配置 + 编译 ──────────────────────────────────────────────
echo "配置 (CMAKE_BUILD_TYPE=${BUILD_TYPE}) ..."
cmake -B build -G Ninja \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DSlint_DIR="$SLINT_DIR" \
    -DSLINT_COMPILER="$SLINT_COMPILER" \
    -DCMAKE_CXX_FLAGS="-w" \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

# ── 生成 clang 索引文件 ────────────────────────────────────────
if [[ -f build/compile_commands.json ]]; then
    ln -sf build/compile_commands.json compile_commands.json
    echo "已生成 compile_commands.json"
fi

echo "编译 (并行: ${JOBS}) ..."
cmake --build build -j"$JOBS"

echo ""
echo "编译完成: build/softRenderer_14"

# ── 运行 ──────────────────────────────────────────────────────
if $RUN; then
    echo ""
    echo "运行 softRenderer_14 ..."
    exec ./build/softRenderer_14
fi
