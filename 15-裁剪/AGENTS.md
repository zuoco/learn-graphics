# AGENTS.md

C++17 软件光栅化渲染器，模拟 OpenGL 风格的 GPU 管线。当前阶段 `15-裁剪` 实现 Sutherland-Hodgman 视锥体裁剪。

## Build & run

```bash
# 一键编译运行（bash，Linux/macOS）
./build_and_run.sh

# 仅编译不运行
./build_and_run.sh -b

# Release 模式
./build_and_run.sh -r

# 手动 CMake
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

可执行文件名：**`softRenderer_15`**（不是 `softRenderer`）。

没有测试框架，验证靠目视运行结果。

## 窗口框架：Slint（非 Win32）

项目使用 **Slint** 作为跨平台窗口/UI 框架，不是 Win32 API。入口是 `int main()`，不是 `wWinMain`。

- Slint SDK 通过 `slint/` 符号链接引入（指向 `../slint`）
- CMake 通过 `CMAKE_PREFIX_PATH` 查找 Slint，`slint_target_sources()` 编译 `.slint` UI 文件
- UI 定义在 `ui/appwindow.slint`：800×600 窗口，Image 填满窗口显示渲染结果
- 渲染循环：`slint::Timer` 每 16ms 触发 → drawElement → `SharedPixelBuffer` 传给 Slint Image

## 渲染管线（`GPU::drawElement` 内按序执行）

1. **顶点着色** — `vertexShaderStage` 遍历 EBO 索引，调用 `Shader::vertexShader`
2. **裁剪** — `Clipper::doClipSpace` 用 Sutherland-Hodgman 对 7 个裁剪平面裁剪
3. **NDC 变换** — 透视除法
4. **屏幕映射** — `screenMatrix` 将 NDC 映射到像素坐标
5. **光栅化** — 直线 Bresenham，三角形包围盒扫描 + 重心坐标插值
6. **片元着色** — 逐像素调用 `fragmentShader`，写入 FrameBuffer

## 模块与入口

- **`gpu/`** — 渲染核心。GPU 单例（`sgl` 宏）管理 VBO/EBO/VAO/Shader/FrameBuffer
- **`math/`** — 纯头文件模板库，列主序矩阵（`Matrix44` 下标：m0 m4 m8 m12 / m1 m5 m9 m13 / ...）
- **`application/`** — Application 单例（`app` 宏），当前仅存储 WIDTH/HEIGHT，窗口由 Slint 管理
- **`global/base.h`** — `RGBA` 结构体、`ARRAY_BUFFER`/`DRAW_TRIANGLES` 等常量
- **`main.cpp`** — 入口，初始化 GPU → prepare() 配置 VBO/EBO/VAO → Slint Timer 驱动渲染

## 代码风格

- 注释语言：中文
- 类名大驼峰，成员变量 `m` 前缀 + 大驼峰，函数名大驼峰
- 单例宏：`#define app Application::getInstance()`、`#define sgl GPU::getInstance()`
- 矩阵乘法顺序：`Projection * View * Model * Position`

## 颜色格式

- 着色器内部：float 0.0–1.0
- `RGBA` 结构体：byte，内存顺序 B-G-R-A（与 `slint::Rgba8Pixel` 一致，无需交换通道）
- `vectorToRGBA` 负责 float→byte 转换（乘以 255）

## Shader 系统

`Shader` 抽象基类定义 `vertexShader`/`fragmentShader` 纯虚接口。`DefaultShader` 实现 MVP 变换。添加新 Shader：继承 `Shader`，在 `main.cpp` 中 `sgl->useProgram(yourShader)`。

## 已知限制

- 无深度缓冲（FrameBuffer 仅颜色缓冲），存在遮挡错误风险
- 硬编码参数：窗口 800×600、相机位置、旋转速度在 `main.cpp`
- 未使用智能指针，GPU 析构时手动释放
- 多处 `assert(false)` 处理非法状态，Release 下可能导致未定义行为
