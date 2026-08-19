# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 项目概览

C++17 软件光栅化渲染器，模拟 GPU 图形管线。使用 **Slint** 作为跨平台窗口/UI 框架。注释以中文为主。

## 构建

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

产出 `softRenderer_15` 可执行文件。Slint 依赖通过 `third_party/slint -> ../slint` 符号链接引入，CMake 通过 `CMAKE_PREFIX_PATH` 查找。

Release 构建：

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

没有测试框架，验证靠目视运行结果。

## 架构

### 渲染管线（`GPU::drawElement` 内按序执行）

1. **顶点着色** — `vertexShaderStage` 遍历 EBO 索引，对每个顶点调用 `Shader::vertexShader`
2. **裁剪** — `Clipper::doClipSpace` 用 Sutherland-Hodgman 算法对 7 个裁剪平面裁剪图元
3. **NDC 变换** — 透视除法（`perspectiveDivision`）
4. **屏幕映射** — `screenMatrix` 将 NDC 映射到像素坐标
5. **光栅化** — `Raster::rasterize`：直线用 Bresenham，三角形用包围盒扫描+重心坐标插值
6. **片元着色** — 逐像素调用 `Shader::fragmentShader`，写入 FrameBuffer

### 模块

- **`gpu/`** — 渲染核心，仿 OpenGL API 设计。GPU 单例 (`sgl` 宏) 管理 VBO/EBO/VAO/Shader/FrameBuffer。`dataStructures.h` 定义 `VsOutput`（顶点输出：位置+颜色+UV）、`FsOutput`（片元输出：像素坐标+深度+RGBA）
- **`math/`** — 纯头文件模板数学库。`Vector2/3/4`、`Matrix33/44`（列主序），`mathFunctions.h` 含 lerp/dot/cross/normalize/变换矩阵/perspective 等
- **`application/`** — Application 单例 (`app` 宏)，当前主要是 WIDTH/HEIGHT 占位，实际窗口由 Slint 管理
- **`global/base.h`** — `RGBA` 结构体（内存布局 B-G-R-A 与 Slint Rgba8Pixel 对齐）、`ARRAY_BUFFER`/`DRAW_TRIANGLES` 等常量、`byte` 别名
- **`ui/appwindow.slint`** — Slint UI：800×600 窗口，Image 填满窗口显示渲染结果

### Shader 系统

`Shader` 抽象基类定义 `vertexShader` 和 `fragmentShader` 纯虚接口。`DefaultShader` 实现 MVP 变换（`Projection * View * Model * Position`）和纯色输出。`getVector` 工具函数从 VBO 按 binding/layout 读取顶点属性。添加新 Shader 时继承 `Shader` 并在 `main.cpp` 中实例化。

### 关键数据流

`main.cpp` 创建 VBO（position/color/UV）、EBO、VAO → `prepare()` 配置顶点属性 binding → Slint Timer 每 16ms 触发 `render()` → 更新 MVP 矩阵 → drawElement → FrameBuffer 像素通过 `SharedPixelBuffer` 传给 Slint Image 显示。

### 颜色格式

- 着色器内部：float 0.0–1.0
- FrameBuffer `RGBA`：byte 0–255，内存顺序 B-G-R-A（与 `slint::Rgba8Pixel` 一致，无需再交换通道）
- `vectorToRGBA` 负责 float→byte 转换（乘以 255）

### 已知限制

- 无深度缓冲（FrameBuffer 仅颜色缓冲），存在遮挡错误风险
- 硬编码参数：窗口 800×600、相机位置、旋转速度在 `main.cpp` 中
- 未使用智能指针，GPU 析构时手动释放
- 多处 `assert(false)` 处理非法状态，Release 下可能导致未定义行为
