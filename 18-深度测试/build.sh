#!/bin/bash
set -e

BUILD_TYPE="Debug"
CLEAN=false
RUN=true

show_help() {
    echo "用法: $0 [选项]"
    echo ""
    echo "一键编译并运行 softRenderer_18"
    echo ""
    echo "选项:"
    echo "  -r, --release    Release 模式构建"
    echo "  -c, --clean      清理 build 目录后重新构建"
    echo "  -b, --build-only 仅编译，不运行"
    echo "  -h, --help       显示帮助信息"
    exit 0
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        -r|--release)
            BUILD_TYPE="Release"
            shift
            ;;
        -c|--clean)
            CLEAN=true
            shift
            ;;
        -b|--build-only)
            RUN=false
            shift
            ;;
        -h|--help)
            show_help
            ;;
        *)
            echo "未知选项: $1"
            show_help
            ;;
    esac
done

PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$PROJECT_DIR/build"

# ── 定位 Slint SDK ──────────────────────────────────────────────
# 优先使用项目内的 slint/，否则回退到上一级目录（本系列课程共享的 SDK）
if [ -d "$PROJECT_DIR/slint" ]; then
    SLINT_DIR="$PROJECT_DIR/slint"
elif [ -d "$PROJECT_DIR/../slint" ]; then
    SLINT_DIR="$(cd "$PROJECT_DIR/../slint" && pwd)"
else
    echo "错误: 找不到 Slint SDK (slint/ 或 ../slint/)"
    exit 1
fi

# 本目录 CMakeLists 用 set(CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/slint") 硬编码 SDK 位置
# （普通变量会遮蔽命令行 -D 传入的 cache 变量），因此 slint/ 软链接是必须的，-D 只是兜底
if [ ! -e "$PROJECT_DIR/slint" ]; then
    echo "==> 创建 slint -> $SLINT_DIR 软链接"
    ln -sfn "$SLINT_DIR" "$PROJECT_DIR/slint"
fi
echo "==> 使用 Slint SDK: $SLINT_DIR"

# ── 清理过期 CMake 缓存 ─────────────────────────────────────────
# 本目录的 build/ 由旧仓库路径 (learn-opengl-slint/18-depthTest) 配置，缓存已失效，
# 检测到缓存指向其他目录时自动清理，避免 cmake 报错
if [ -f "$BUILD_DIR/CMakeCache.txt" ]; then
    OLD_HOME="$(grep -m1 '^CMAKE_HOME_DIRECTORY:' "$BUILD_DIR/CMakeCache.txt" | cut -d= -f2)"
    if [ -n "$OLD_HOME" ] && [ "$OLD_HOME" != "$PROJECT_DIR" ]; then
        echo "==> 检测到过期 CMake 缓存（指向 $OLD_HOME），自动清理..."
        rm -rf "$BUILD_DIR"
    fi
fi

if $CLEAN && [ -d "$BUILD_DIR" ]; then
    echo "==> 清理 build 目录..."
    rm -rf "$BUILD_DIR"
fi

mkdir -p "$BUILD_DIR"

echo "==> CMake 配置 ($BUILD_TYPE)..."
cmake -S "$PROJECT_DIR" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DCMAKE_PREFIX_PATH="$SLINT_DIR"

# 软链接 compile_commands.json 到项目根，供 clangd 发现（-sfn 可重复执行，-c 清理后下次运行自动重建）
ln -sfn build/compile_commands.json "$PROJECT_DIR/compile_commands.json"

echo "==> 编译..."
cmake --build "$BUILD_DIR" -j"$(nproc)"

if $RUN; then
    echo "==> 运行..."
    "$BUILD_DIR/softRenderer_18"
fi
