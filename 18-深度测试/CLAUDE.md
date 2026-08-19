# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 项目概述

C++17 软件光栅化渲染器（工程名 `Graphic`），完全 CPU 模拟 GPU 管线，通过 Slint 窗口显示。本目录是系列教程第 18 课：**深度测试（Z-Buffer / DEPTH_TEST）**——`FrameBuffer` 新增 `float* mDepthBuffer`，`GPU` 新增 `depthFunc()` 状态接口，管线在片段着色后、写颜色前用 `GPU::depthTest()` 决定片段去留。

技术栈：C++17 / CMake 3.12+ / Slint C++ SDK v1.15.1（共享 SDK 在 `../slint/`，**勿修改**）/ stb_image / 自研模板数学库（`math/`）。同系列模板与构建修复史见 `../17-面剔除/CLAUDE.md`。

## 构建与运行

```bash
./build.sh            # 一键编译并运行（Debug）
./build.sh -r         # Release 模式
./build.sh -c         # 清理 build 目录后重建
./build.sh -b         # 仅编译不运行
```

或手动：`cmake -S . -B build && cmake --build build`（需先 `ln -s ../slint slint`）。

- 可执行目标 `softRenderer_18`；库目标 `applicationLib_18`、`gpuLib_18`（名字带 `_18` 后缀，改 CMakeLists 时保持一致）。`assets/` 在配置时拷入 build 目录。
- `build.sh` 自动完成：定位 Slint SDK（优先项目内 `slint/`，否则回退 `../slint/`，**勿修改** SDK 本身）→ 创建 `slint -> ../slint` 软链接 → 检测并清理指向旧仓库路径（`learn-opengl-slint/18-depthTest`）的过期 CMake 缓存 → 配置编译 → 运行；同时生成 `compile_commands.json` 软链接供 clangd 使用。
- CMakeLists 用 `set(CMAKE_PREFIX_PATH ...)` 定位 Slint（普通变量会遮蔽命令行 `-D`，软链接是必需的，脚本已处理）；并链接了 Slint 静态库的系统依赖（Freetype/Fontconfig/libinput/xkbcommon/libudev/gbm/libseat，2026-08 从 17 课移植的修复）。
- 无测试框架，验证方式为视觉输出（见「本课核心」）；无显示器时 `QT_QPA_PLATFORM=offscreen ./build/softRenderer_18`。

## 渲染管线（`GPU::drawElement` 为入口）

1. 顶点着色（按 EBO 索引逐顶点跑 `DefaultShader::vertexShader`，`P*V*M*pos`）
2. Sutherland-Hodgman 裁剪（7 个 CVV 平面，扇形拆解）
3. 透视除法（`xyz /= w`，颜色/UV 乘 `1/w`，`trim` 到 `[-1,1]`）
4. 背面剔除（`Clipper::cullFace`，`mEnableCullFace{ true }` 默认开启）
5. 屏幕映射（`mScreenMatrix`，NDC → 像素）
6. 光栅化（`Raster::rasterize`，三角形包围盒 + 叉积测试）
7. 透视恢复（颜色/UV 除以插值后的 `1/w`）
8. 片段循环（本课核心）：

```cpp
FsOutput fsOutput;                       // 声明在循环外，复用
for (auto& vsOut : rasterOutputs) {
    mShader->fragmentShader(vsOut, fsOutput);   // 填 mPixelPos / mDepth / mColor
    if (mEnableDepthTest && !depthTest(fsOutput)) continue;  // 深度测试失败 → 丢弃
    mFrameBuffer->mColorBuffer[pixelPos] = fsOutput.mColor;  // 通过 → 写颜色
}
```

注意：fragment shader 先于深度测试执行（shader 无早退）；深度缓冲只在测试**通过**时写入（`depthTest()` 返回 true 的分支内）。

## 本课核心：深度测试

- 常量（`global/base.h`）：`DEPTH_TEST = 2`；深度函数仅 `DEPTH_LESS = 0` / `DEPTH_GREATER = 1` 两种（无 EQUAL/LEQUAL 等）。
- **默认状态**（`gpu/gpu.h`）：`mEnableDepthTest{ true }` 默认**开启**（与 OpenGL 默认关闭不同，同面剔除设定）、`mDepthFunc{ DEPTH_LESS }`。demo 未显式调用 `depthFunc()`。
- `FrameBuffer` 构造时 `mDepthBuffer` 填 `1.0f`（最大深度）；**`GPU::clear()` 每帧把颜色和深度都重置为 1.0f**——不调用 clear 深度会跨帧累积。
- `GPU::depthTest(const FsOutput&)`：`DEPTH_LESS` 通过条件 `新z < 旧z`，`DEPTH_GREATER` 反之；通过才更新 `mDepthBuffer` 并返回 true；default 分支返回 false（丢弃）。比较的是**屏幕空间 z**——`DefaultShader::fragmentShader` 里 `output.mDepth = input.mPosition.z`。
- `enable(DEPTH_TEST)` / `disable(DEPTH_TEST)` 由 `GPU::enable/disable` 的 switch 处理（与 CULL_FACE 同处）。
- 演示（`main.cpp`）：vao0 三色三角形（红/绿/蓝，z=0）先画，vao1 黄色三角形（z=-0.3，**更远**）后画，两者有重叠区；相机在 z=2、FOV 60°、near 0.1 far 100。**没有深度测试时后画的黄色会错误覆盖重叠区；开启后近处三角形片段胜出**。`transform()` 里旋转/相机动画已注释（静态画面）。验证：重叠区应显示三色三角形而非黄色；可临时 `disable(DEPTH_TEST)` 对比。

## 代码约定

- 命名：类大驼峰；成员 `m` 前缀 + 大驼峰；函数小驼峰；宏全大写下划线；数学模板别名 `f`/`i` 后缀（`vec3f`、`mat4f`）；`sgl` 宏访问 `GPU` 单例。
- 矩阵列主序；`math::perspective` FOV 基于 Y 轴；`screenMatrix` 把 NDC `(-1,-1)` 映射到屏幕左下角 `(0,0)`。
- API 刻意模仿 OpenGL ES 状态机（`genBuffer`/`bindBuffer`/`vertexAttributePointer`/`useProgram`/`drawElement`）。
- 裸指针 `new`/`delete`（`~GPU()` 统一释放 Buffer/VAO）。
- `RGBA` 布局 `{mR,mG,mB,mA}` 与 `slint::Rgba8Pixel` 一致，帧缓冲可零拷贝包装为 `slint::SharedPixelBuffer` 推给 `app.slint` 的 `Image`（无 Y 翻转、无 R/B 交换）。
- `main.cpp` 用 `slint::Timer`（16ms）驱动渲染循环，每帧把 `mColorBuffer` 包装成 `slint::Image` 更新 `rendered-image` 属性。

## 编码（重要）

- `gpu/` 下源文件（.cpp/.h）为 **GBK 中文注释 + CRLF 行尾**：Read 工具直接读会乱码，先 `iconv -f GBK -t UTF-8 <file>`；编辑时保持原编码与行尾，勿整文件另存为 UTF-8。
- `main.cpp` 是 UTF-8，但注释已被损坏为 U+FFFD 替换符（0xEF 0xBF 0xBD，一次有损 GBK→UTF-8 转换的遗留）——**不可恢复，别尝试"修复"**；改到这里直接删掉或换英文注释。
- `global/base.h`、`math/`、`ui/app.slint` 为纯 ASCII，无此问题。

## 文档

- 本目录 `AGENTS.md` 内容基本准确（Linux + Slint 描述），但未提及构建脚本与缓存问题；与其冲突时以本文件为准。
- `../17-面剔除/CLAUDE.md` 记录了系列性构建修复（如 Slint 系统库链接、前缀路径改为 `list(APPEND ...)`）；18 课的 CMakeLists 已于 2026-08 移植同样的修复。
