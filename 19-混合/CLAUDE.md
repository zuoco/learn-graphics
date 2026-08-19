# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 项目概述

C++17 软件光栅化渲染器（工程名 `Graphic`），完全 CPU 模拟 GPU 管线，通过 Slint 窗口显示。本目录是系列教程第 19 课：**混合（Alpha Blending / BLENDING）**——`GPU` 新增 `mEnableBlending` 状态与 `blend()` 方法，管线在深度测试通过后、写颜色缓冲前执行混合；混合公式**硬编码**为源 Alpha 混合（`src*α + dst*(1-α)`），没有 OpenGL 式的 `blendFunc()/blendEquation()` 接口。

技术栈：C++17 / CMake 3.12+ / Slint C++ SDK v1.15.1（共享 SDK 在 `../slint/`，**勿修改**）/ stb_image / 自研模板数学库（`math/`）。本课**没有** README、`ui/` 子目录（`ui.slint` 在课目录根下，与 18 课不同）；同系列模板与构建修复史见 `../17-面剔除/CLAUDE.md`、`../18-深度测试/CLAUDE.md`。

## 构建与运行

```bash
./build.sh            # 一键编译并运行（Debug）
./build.sh -r         # Release 模式
./build.sh -c         # 清理 build 目录后重建
./build.sh -b         # 仅编译不运行
```

或手动：`cmake -S . -B build && cmake --build build`（需 `slint -> ../slint` 软链接，已创建）。

- 可执行目标 `softRenderer_19`；库目标 `applicationLib_19`、`gpuLib_19`（名字带 `_19` 后缀）。`assets/` 在配置时拷入 build 目录。
- `build.sh` 自动完成：定位 Slint SDK（优先项目内 `slint/`，否则回退 `../slint/`，**勿修改** SDK 本身）→ 创建 `slint -> ../slint` 软链接 → 检测并清理指向旧仓库路径（`learn-opengl-slint/19-blending`）的过期 CMake 缓存 → 配置编译 → 运行；同时生成 `compile_commands.json` 软链接供 clangd 使用。
- 子目录 CMakeLists 用 `file(GLOB_RECURSE ... *.cpp)` 收集源文件，新增 .cpp 在 reconfigure 时自动纳入，无需改 CMakeLists。
- 系列根目录的聚合构建（`add_subdirectory(19-混合)`）可正常编译本课。
- 无测试框架，验证方式为视觉输出（见「本课核心」）；无显示器时 `QT_QPA_PLATFORM=offscreen ./build/softRenderer_19`（已实测可运行）。

## 构建修复记录（2026-08，已应用）

本课原状无法用当前共享 SDK 编译，两处修复已移植并实测完整构建通过（系列修复史见 `../17-面剔除/CLAUDE.md`、`../18-深度测试/CLAUDE.md`）：

1. `main.cpp`：删除 `#include "slint_image.h"`——当前 SDK 无此头（图片 API 位于 `slint/include/slint/private/slint_image.h`，`slint.h` 传递包含，`slint::Image`/`SharedPixelBuffer`/`Rgba8Pixel`/`Timer` 均可用）；旧二进制（2026-04）用旧版 SDK 构建。
2. `CMakeLists.txt`：`set(CMAKE_PREFIX_PATH ...)` 改为 `list(APPEND ...)`（不遮蔽命令行 -D）；追加 Freetype/Fontconfig/libinput/xkbcommon/libudev/gbm/libseat 的 `find_package`/`pkg_check_modules` 与 `target_link_libraries` 链接（否则 `undefined reference to 'FcConfigDestroy'`）；加 `target_include_directories(... "${CMAKE_SOURCE_DIR}/slint/include")`（18 课 CMakeLists.txt:43 同款）。系统包安装清单见 `../依赖安装.md`。未做 `SLINT_STYLE` 设置，默认样式可正常构建。

## 渲染管线（`GPU::drawElement` 为入口）

与 18 课相同的 11 阶段：顶点着色（按 EBO 索引跑 `DefaultShader::vertexShader`，`P*V*M*pos`）→ Sutherland-Hodgman 裁剪 → 透视除法（`xyz/=w`，颜色/UV 乘 `1/w`，`trim` 钳制）→ 背面剔除（默认开启，CCW 正面）→ 屏幕映射 → 光栅化（`Raster::rasterize` 包围盒+叉积）→ 透视恢复 → 片段循环（本课核心）：

```cpp
mShader->fragmentShader(rasterOutputs[i], fsOutput);
pixelPos = fsOutput.mPixelPos.y * mFrameBuffer->mWidth + fsOutput.mPixelPos.x;

if (mEnableDepthTest && !depthTest(fsOutput)) continue;  // 深度不过 → 丢弃（不混合）

RGBA color = fsOutput.mColor;
if (mEnableBlending) { color = blend(fsOutput); }        // ← 19 课新增

mFrameBuffer->mColorBuffer[pixelPos] = color;
```

## 本课核心：混合

- 常量（`global/base.h`）：`BLENDING = 3`；`GPU::enable()/disable()` 的 switch 中与 `CULL_FACE`/`DEPTH_TEST` 同处处理（gpu.cpp:141-173）。
- **默认关闭**：`mEnableBlending{ false }`（与深度测试/面剔除默认开启相反）；demo 在 `prepare()` 里显式 `sgl->enable(BLENDING)`（main.cpp:98）。
- `GPU::blend(const FsOutput&)`（gpu.cpp:419-434）：`dst` 取颜色缓冲当前像素，`src` 取片元颜色；`weight = src.mA / 255.0f`；**四个通道**（含 Alpha）都做 `result = src*weight + dst*(1-weight)`。无预乘 Alpha、无逐通道因子——公式固定写死。
- 混合发生在**深度测试通过之后**：透明三角形若被更近的遮挡物挡住会先被深度测试丢弃（本课 demo 手动按远→近排序绘制，无透明排序机制——后画透明物时保证其在已画不透明物之前）。
- `FrameBuffer::mColorBuffer` 每帧被 `GPU::clear()` 重置为 `RGBA(0,0,0,0)`（Alpha 也为 0）。
- demo（main.cpp）：三个三角形共用一组 EBO/UV，各自 VAO。绘制顺序：不透明黄色（alpha=1.0，z=-0.8，最远）→ 半透明蓝色（alpha=0.5，z=-0.5）→ 半透明红色（逐顶点 alpha=0.3，z=0，最近）。`transform()` 里旋转/相机动画已注释（静态场景，相机 z=2、FOV 60°、near 0.1 far 100）。验证：重叠区应呈现黄+蓝、蓝+红的混合色；注释掉 main.cpp:98 的 `sgl->enable(BLENDING)` 对比可观察差异。

## 代码约定

- 命名：类大驼峰；成员 `m` 前缀；函数小驼峰；宏全大写下划线；数学模板别名 `f`/`i` 后缀（`vec3f`、`mat4f`）；`sgl` 宏访问 `GPU` 单例。
- 矩阵列主序；`math::perspective` FOV 基于 Y 轴；`screenMatrix` 把 NDC `(-1,-1)` 映射到屏幕左下角 `(0,0)`。
- API 刻意模仿 OpenGL ES 状态机（`genBuffer`/`bindBuffer`/`vertexAttributePointer`/`useProgram`/`drawElement`）；裸指针 `new`/`delete`（`~GPU()` 统一释放）。
- **`RGBA` 结构体内存布局是 BGRA**（`global/base.h` 按 `mB,mG,mR,mA` 顺序声明），与 18 课 CLAUDE.md 中"零拷贝包装"的说法不同：main.cpp:247-256 逐字段复制到 `slint::Rgba8Pixel`（注释明言"将 GPU 的 BGRA framebuffer 转换为 Slint 的 RGBA 格式"）。
- `main.cpp` 用 `slint::Timer`（16ms）驱动渲染循环，每帧把颜色缓冲包装成 `slint::Image` 更新 `ui.slint` 的 `framebuffer-image` 属性（`image-rendering: pixelated`，窗口 800×600）。生成的 `ui.h` 由 `slint_target_sources(softRenderer_19 ui.slint)` 产出。

## 编码（重要）

本课的编码情况与 18 课**不同**，逐文件确认过：

- **干净 UTF-8，可直接读写**：`main.cpp`、`gpu/gpu.cpp`、`gpu/clipper.cpp`、`gpu/raster.cpp`、`gpu/shader.cpp`、`gpu/shader.h`、`gpu/dataStructures.h`、`math/` 大部、`application/image.cpp`。
- **乱码注释，勿整体"修复"**：`gpu/gpu.h`（VBO/EBO 注释）、`gpu/frameBuffer.h`（类注释，GBK+U+FFFD 混杂）、`gpu/shader/defaultShader.cpp`（GBK 字节，可用 `iconv -f GBK -t UTF-8` 查看）、`math/vector.h`（含 U+FFFD）。在这些文件里新增注释请用英文/ASCII。
- **纯 ASCII**：`global/base.h`、`math/math.h`、`math/matrix.h`、`gpu/vao.h`、`gpu/bufferObject.h`、`application/stb_image.h`、`application/image.h`、`ui.slint`。
- `gpu/`、`math/` 下大量文件是 **CRLF 行尾**，编辑时保持原行尾，勿整文件转换。

## 文档

- 本课无 README/AGENTS.md；系列整体说明见 `../README.md`（第 19 行表格：混合管线完善）。
- 系列构建修复史（Slint 系统库链接、`list(APPEND CMAKE_PREFIX_PATH)` 等）记录在 `../17-面剔除/CLAUDE.md` 与 `../18-深度测试/CLAUDE.md`；18 课的 CMakeLists 是修复后的参考模板。
