#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
cd "$SCRIPT_DIR"

JOBS=$(nproc 2>/dev/null || echo 4)
CLEAN_ONLY=false
NO_RUN=false

while [[ $# -gt 0 ]]; do
    case "$1" in
        -c|--clean)
            CLEAN_ONLY=true
            shift
            ;;
        -j|--jobs)
            JOBS="$2"
            shift 2
            ;;
        -n|--no-run)
            NO_RUN=true
            shift
            ;;
        -h|--help)
            echo "用法: $0 [选项]"
            echo ""
            echo "选项:"
            echo "  -c, --clean    仅清理 build/ 目录"
            echo "  -j, --jobs N   指定并行编译任务数 (默认: $JOBS)"
            echo "  -n, --no-run   仅编译，不运行"
            echo "  -h, --help     显示此帮助信息"
            exit 0
            ;;
        *)
            echo "未知选项: $1"
            exit 1
            ;;
    esac
done

if [ "$CLEAN_ONLY" = true ]; then
    echo "清理 build/ 目录..."
    rm -rf build
    echo "清理完成"
    exit 0
fi

echo "========================================"
echo "  13-数据重构 单章构建"
echo "========================================"
echo ""

echo "[1/4] CMake 配置..."
cmake -B build -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DSlint_DIR="$PROJECT_ROOT/slint/lib/cmake/Slint"
echo ""

echo "[2/4] 编译 (并行任务数: $JOBS)..."
cmake --build build -j"$JOBS"
echo ""

echo "[3/4] 构建完成"
echo ""

if [ "$NO_RUN" = false ]; then
    echo "[4/4] 运行程序..."
    echo ""
    exec "$SCRIPT_DIR/build/softRenderer_13"
else
    echo "可执行文件: $SCRIPT_DIR/build/softRenderer_13"
    echo ""
    echo "运行: $SCRIPT_DIR/build/softRenderer_13"
fi
