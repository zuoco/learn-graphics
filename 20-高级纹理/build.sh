#!/usr/bin/env bash
set -euo pipefail

# 一键编译并运行软件渲染器（20-高级纹理）
cd "$(dirname "$0")"
PROJECT_ROOT="$(pwd)"

# 若 build 缓存来自其他路径（例如整个项目被复制过），先清空旧构建产物
if [ -f build/CMakeCache.txt ] && ! grep -q "CMAKE_HOME_DIRECTORY:INTERNAL=${PROJECT_ROOT}$" build/CMakeCache.txt; then
	echo "检测到过期的 build 缓存，正在重新生成 build/ ..."
	cmake -E remove_directory build
fi

# 定位 Slint：优先项目内 ./slint，其次上级目录 ../slint
SLINT_DIR=""
for candidate in "slint/lib/cmake/Slint" "../slint/lib/cmake/Slint"; do
	if [ -d "$candidate" ]; then
		SLINT_DIR="$(cd "$candidate" && pwd)"
		break
	fi
done

CMAKE_EXTRA_ARGS=()
if [ -n "$SLINT_DIR" ]; then
	CMAKE_EXTRA_ARGS+=("-DSlint_DIR=$SLINT_DIR")

	# 当前 Slint 为静态库，且其 CMake 导出未携带系统依赖，需要手动链接 fontconfig
	SLINT_ROOT="$(cd "$(dirname "$SLINT_DIR")/../.." && pwd)"
	if { [ -f "$SLINT_ROOT/lib64/libslint_cpp.a" ] || [ -f "$SLINT_ROOT/lib/libslint_cpp.a" ]; } \
		&& [ ! -f "$SLINT_ROOT/lib64/libslint_cpp.so" ] && [ ! -f "$SLINT_ROOT/lib/libslint_cpp.so" ]; then
		CMAKE_EXTRA_ARGS+=("-DCMAKE_EXE_LINKER_FLAGS=-lfontconfig")
	fi
fi

# 配置项目（CMake 会在源文件变化时自动重新生成构建规则）
cmake -S . -B build "${CMAKE_EXTRA_ARGS[@]}"

# 并行编译
cmake --build build -j

# 启动渲染器，透传额外参数
if [ -x ./build/softRenderer_20 ]; then
	exec ./build/softRenderer_20 "$@"
elif [ -x ./build/softRenderer ]; then
	exec ./build/softRenderer "$@"
else
	echo "错误：未找到编译产物（build/softRenderer_20）" >&2
	exit 1
fi
