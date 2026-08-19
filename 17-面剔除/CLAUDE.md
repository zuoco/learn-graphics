# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 项目概述

C++17 软件渲染器（工程名 `Graphic`），模拟 GPU 图形管线（顶点变换 → 视锥裁剪 → 光栅化 → 片段着色），完全 CPU 计算，通过 Slint 窗口显示。本目录是系列教程第 17 课：**面剔除（Face Culling）**——`GPU` 新增 `enable(CULL_FACE)`、`frontFace()`、`cullFace()` 状态接口，`Clipper::cullFace()` 在 NDC 空间用三角形法向量的 z 分量符号判断正/背面并剔除。

技术栈：C++17 / CMake 3.12+ / Slint C++ SDK v1.15.1（共享 SDK 在 `../slint/`，**勿修改**）/ stb_image / 自研模板数学库（`math/`）。

## 构建与运行

```bash
./build_and_run.sh            # 一键构建并运行（Debug）
./build_and_run.sh -r         # Release 模式
./build_and_run.sh -c         # 清理 build 目录后重建
./build_and_run.sh -b         # 仅编译不运行
```

或手动：`cmake -S . -B build && cmake --build build`（需先 `ln -s ../slint slint`）。

- 可执行目标：`softRenderer_17`；库目标：`applicationLib_17`、`gpuLib_17`（名字带 `_17` 后缀，改 CMakeLists 时保持一致）。
- Slint SDK 位置：优先项目内 `slint/`（软链接），否则回退上一级 `../slint/`（系列课程共享，**勿修改** SDK 本身）；脚本自动创建软链接，并检测/清理指向旧仓库路径（`learn-opengl-slint/17-CullFace`）的过期 CMake 缓存。
- 脚本同时生成 `compile_commands.json` 软链接供 clangd 使用。
- 无测试框架，验证方式为视觉输出：运行后观察窗口中绕 Y 轴旋转的三角形——背面朝相机时应消失。

### 历史修复（2026-08 已应用，勿回退）

本目录曾无法编译，相对 11–16 课缺失的现代化改造已修复：`main.cpp` 删除旧 SDK 头文件 `slint_image.h`/`slint_timer.h`（v1.15.1 中不存在，Timer/Image/SharedPixelBuffer 均由 `slint.h` 提供）；`CMakeLists.txt` 将 `set(CMAKE_PREFIX_PATH ...)` 改为 `list(APPEND ...)`、补充 Slint 静态库依赖的系统库链接（Freetype/Fontconfig/libinput/xkbcommon/libudev/gbm/libseat）与 `slint/include` 包含目录。

## 渲染管线（`GPU::drawElement` 为入口）

1. **顶点着色**：按 EBO 索引逐顶点调 `Shader::vertexShader`（`DefaultShader` 做 `P * V * M * pos`），输出裁剪坐标 `VsOutput`
2. **裁剪**：`Clipper::doClipSpace`（Sutherland-Hodgman，7 个 CVV 平面），结果扇形拆解
3. **透视除法** `GPU::perspectiveDivision`：`xyz /= w`，颜色、UV 乘 `1/w`，并 `trim` 到 `[-1, 1]`
4. **面剔除**（本课新增）：`drawMode == DRAW_TRIANGLES && mEnableCullFace` 时逐三角形调 `Clipper::cullFace()`（见下）
5. **屏幕映射**：`mScreenMatrix` 把 NDC 映射到像素坐标
6. **光栅化**：`Raster::rasterize`（三角形包围盒 + 叉积测试；线 Bresenham）
7. **透视恢复** `GPU::perspectiveRecover`：颜色、UV 除以插值后的 `1/w`
8. **片段着色**：`Shader::fragmentShader` 逐像素写 `FrameBuffer`

**呈现**：`main.cpp` 的 `slint::Timer`（16ms）调 `render()` 后，用 `slint::SharedPixelBuffer<slint::Rgba8Pixel>` 直接包装 `mColorBuffer` 转 `slint::Image` 推给 `app.slint` 的 `Image` 元素（无 Y 翻转、无 R/B 交换——与 16 课的 `createImageFromFrameBuffer` 不同）。

## 本课核心：面剔除

- 状态常量（`global/base.h`）：`CULL_FACE = 1`；`frontFace()` 取值 `FRONT_FACE_CW = 0` / `FRONT_FACE_CCW = 1`；`cullFace()` 取值 `FRONT_FACE = 0` / `BACK_FACE = 1`（⚠️ 与 OpenGL 不同，OpenGL 的 `FRONT_FACE` 是绕序枚举）
- `Clipper::cullFace(frontFace, cullFace, v0, v1, v2)`：对 NDC 空间顶点求 `cross(v1-v0, v2-v0)`，按 `normal.z` 符号判断。NDC 为右手系、z 正方向朝向屏幕外：**CCW 为正面时 `normal.z > 0` 是正面；CW 为正面时 `normal.z < 0` 是正面**
- **默认状态**：`gpu/gpu.h` 中 `mEnableCullFace{ true }` 默认**开启**（与 OpenGL 默认关闭不同）、`mFrontFace{ FRONT_FACE_CCW }`、`mCullFace{ BACK_FACE }`——不调用 `enable(CULL_FACE)` 剔除也生效，demo 里的 `enable()` 只是显式声明
- **返回语义有误导性**：`cullFace()` 返回 `true` 表示"保留该三角形"（不是"被剔除"）；`GPU::drawElement` 中仅 `true` 才插入 `cullOutputs`
- 剔除发生在裁剪 + 透视除法**之后**、屏幕映射**之前**
- 演示：`prepare()` 中 `enable(CULL_FACE); frontFace(FRONT_FACE_CCW); cullFace(BACK_FACE);`，单三角形（indices `{0,1,2}`，CCW）绕 Y 轴旋转，转成背面时消失。可 `disable(CULL_FACE)` 或改绕序对比验证

## 代码约定

- **命名**：类大驼峰；成员 `m` 前缀 + 大驼峰；函数小驼峰；宏全大写下划线；模板别名 `f`/`i` 后缀（`vec3f`、`mat4f`）
- **单例**：`GPU` 单例，宏 `sgl` 全局访问；`math` 库 header-only
- **矩阵列主序**（与 OpenGL 一致）；`math::perspective` FOV 基于 Y 轴；`screenMatrix` 将 NDC `(-1,-1)` 映射到屏幕左下角 `(0,0)`
- **API 风格**：刻意模仿 OpenGL ES 状态机（`genBuffer`/`bindBuffer`/`vertexAttributePointer`/`useProgram`/`drawElement`）
- **内存管理**：普遍裸指针 `new`/`delete`，`~GPU()` 中释放 Buffer/VAO；`Clipper` 以 `assert(outputs.size() == 0)` 为前置条件
- **编码**：全部源文件已统一为 **UTF-8**（2026-08 转换完成；`gpu/clipper.cpp` 仍为 CRLF 行尾，其余为 LF）。**2026-08 已删除全部源码注释**（仅 `main.cpp` 保留）；原含 U+FFFD 损坏字符的阶段头注释与后重写的剔除阶段头均已一并删除；`restore_gpu_header.py` 亦已删除（其依赖的注释和本目录不存在的 git 仓库均无）

## 过时文档

- `AGENTS.md` 已从本目录**删除**（11–16、18–23 课的 AGENTS.md 均已现代化为 Linux + Slint 描述）。若本目录重新出现声称"仅支持 Windows / Win32 `wWinMain` / `softRenderer.exe` / `application.h` 封装窗口 / Slint 未使用"的 AGENTS.md，那是从旧课程拷贝的过时内容：实际情况是 Linux + Slint 显示（`main.cpp` 为 Slint 入口，`app.slint` 定义 `AppWindow`），`application/` 只剩 `image.h/cpp` + `stb_image.h`。
- 本目录内 `slint/` 是指向 `../slint/` 共享 SDK 的软链接（由 `build_and_run.sh` 自动创建，勿删除）。
