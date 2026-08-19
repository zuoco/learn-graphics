# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

详细的项目背景、代码风格与开发注意事项见 `AGENTS.md`，本文件为快速参考。

## 项目概述

C++17 软件渲染器（工程名 `Graphic`），模拟 GPU 图形管线（顶点变换 → 视锥裁剪 → 光栅化 → 片段着色），完全 CPU 计算，通过 Slint 窗口显示。本目录是系列教程第 16 课：**透视校正插值（Perspective-Correct Interpolation）**——顶点着色后属性乘 `1/w`，光栅化阶段插值，片段着色前除以插值的 `1/w` 恢复。

技术栈：C++17 / CMake 3.12+ / Slint C++ SDK v1.15.1（预编译库在 `slint/`，**勿修改**）/ stb_image / 自研模板数学库（`math/`）。

## 构建与运行

```bash
./build_and_run.sh            # 一键构建并运行（Debug）
./build_and_run.sh -r         # Release 模式
./build_and_run.sh -c         # 清理 build 目录后重建
./build_and_run.sh -b         # 仅编译不运行
```

或手动：`cmake -S . -B build && cmake --build build`。

- 可执行目标：`softRenderer_16`；库目标：`applicationLib_16`、`gpuLib_16`（名字带 `_16` 后缀，改 CMakeLists 时保持一致）。
- Slint SDK 位置：优先项目内 `slint/`，否则回退上一级 `../slint/`（系列课程共享）；缺失时脚本会自动创建软链接。
- 无测试框架，验证方式为视觉输出（运行后观察窗口内旋转三角形的纹理/颜色是否正确）。

## 渲染管线（`GPU::drawElement` 为入口）

1. **顶点着色**：按 EBO 索引逐顶点调 `Shader::vertexShader`，输出 `VsOutput`（裁剪坐标 + 颜色 + UV）
2. **裁剪**：`Clipper::doClipSpace`（Sutherland-Hodgman），裁剪结果扇形拆解
3. **透视除法** `GPU::perspectiveDivision`：`xyz /= w`，同时颜色、UV 乘 `1/w`
4. **屏幕映射**：`math::screenMatrix` 把 NDC 映射到像素坐标
5. **光栅化**：`Raster::rasterizeTriangle` 包围盒扫描 + 重心坐标插值 `1/w`、深度、颜色、UV
6. **透视恢复** `GPU::perspectiveRecover`：颜色、UV 除以插值后的 `1/w`
7. **片段着色**：`Shader::fragmentShader` 直接写 `FrameBuffer` 颜色缓冲区
8. **呈现**：`main.cpp` 的 `createImageFromFrameBuffer` 转 `slint::Image`（注意 **Y 轴翻转**：Slint 原点在左上，渲染器在左下），每 16ms 推送

关键约束：新增需要在光栅化阶段插值的属性时，必须同时在 `perspectiveDivision` 乘 `mOneOverW`、在 `perspectiveRecover` 除 `mOneOverW`，否则透视错误。

## 代码约定

- **命名**：类大驼峰；成员 `m` 前缀 + 大驼峰（`mModelMatrix`）；函数小驼峰；宏全大写下划线（`ARRAY_BUFFER`、`DRAW_TRIANGLES`）；模板类型别名 `f`/`i` 后缀（`vec3f`、`mat4f`）
- **单例**：`Application`、`GPU` 均为单例，宏 `app`、`sgl` 全局访问
- **矩阵列主序**（与 OpenGL 一致）；`math::perspective` 的 FOV 基于 Y 轴，near/far 为正；`screenMatrix` 将 NDC `(-1,-1)` 映射到屏幕左下角像素 `(0,0)`
- **API 风格**：`GPU` 刻意模仿 OpenGL ES（`genBuffer`/`bindBuffer`/`vertexAttributePointer`/`useProgram`/`drawElement`）
- **RGBA 结构体**：字段顺序为 `mB, mG, mR, mA`，但构造函数/逻辑按 `mR, mG, mB, mA`；`Image::createImage` 加载后交换 R/B 通道
- **内存管理**：普遍裸指针 `new`/`delete`（BufferObject、FrameBuffer、Shader 等）；`FrameBuffer` 支持外部传入缓冲（`mExternBuffer`）；`Clipper` 以 `assert(outputs.size() == 0)` 为前置条件，Release 下需自行保证
- **注释为中文，但所有源文件当前均为 ASCII 编码**（AGENTS.md 中关于 GBK 编码的说明已过时）；新增中文注释请保持 ASCII 或与所在文件编码一致
- 注释说明 `math/` 目录含 `math.h`（聚合头），AGENTS.md 结构清单未列出
