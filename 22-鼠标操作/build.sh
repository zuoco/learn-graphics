#!/usr/bin/env bash
set -euo pipefail

BUILD_TYPE="Debug"
CLEAN=false
RUN=true

show_help() {
	echo "用法: $0 [选项]"
	echo ""
	echo "一键编译并运行 softRenderer_22"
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

# Qt6 使用系统安装路径，无需手动定位 SDK

CMAKE_EXTRA_ARGS=(
	-DCMAKE_BUILD_TYPE="$BUILD_TYPE"
	-DCMAKE_EXPORT_COMPILE_COMMANDS=ON
)

# 检测过期的 CMake 缓存（build/ 由其他路径配置时），自动重建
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
cmake -S "$PROJECT_DIR" -B "$BUILD_DIR" "${CMAKE_EXTRA_ARGS[@]}"

echo "==> 编译..."
cmake --build "$BUILD_DIR" -j"$(nproc)"

if $RUN; then
	echo "==> 运行..."
	exec "$BUILD_DIR/softRenderer_22" "$@"
fi
