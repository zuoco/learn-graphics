# 14-绘制管线

本章引入**可编程着色器（Shader）** 和完整的**绘制管线（Draw Pipeline）**，将前几章积累的顶点数据管理（VBO/VAO/EBO）、空间变换（MVP 矩阵）和光栅化串联成一个端到端的渲染流程。

> 项目总览、完整章节列表、依赖安装请参见 [顶层 README](../README.md)。

---

## 绘制管线

`GPU::drawElement()` 按以下顺序执行 5 个阶段，模拟 OpenGL 的图形管线：

```
Vertex Shader → 透视除法 → 屏幕映射 → 光栅化 → Fragment Shader
```

| 阶段 | 方法 | 作用 |
|------|------|------|
| 1. **顶点着色** | `vertexShaderStage()` | 按 EBO 索引读取顶点，逐一运行用户提供的 `Shader::vertexShader()`，输出裁剪空间坐标 |
| 2. **透视除法** | `perspectiveDivision()` | 将 `(x, y, z)` 除以 `w`，从裁剪空间转换到 NDC（`[-1, 1]`） |
| 3. **屏幕映射** | `screenMapping()` | 通过预计算的 `mScreenMatrix` 将 NDC 坐标映射为屏幕像素坐标 |
| 4. **光栅化** | `Raster::rasterize()` | 将顶点散点光栅化为逐像素片元（三角形用重心坐标插值，直线用 Bresenham） |
| 5. **片元着色** | `Shader::fragmentShader()` | 对每个片元计算最终颜色，写入 `FrameBuffer` |

---

## 可编程着色器

`Shader`（`gpu/shader.h`）是抽象基类，对应 OpenGL 中可编程管线的概念。子类只需实现两个虚函数：

```cpp
class Shader {
public:
    // 顶点着色器：对每个顶点调用一次
    virtual VsOutput vertexShader(
        const std::map<uint32_t, BindingDescription>& bindingMap, // VAO 中的属性绑定
        const std::map<uint32_t, BufferObject*>& bufferMap,       // 所有 VBO
        const uint32_t& index                                      // 当前顶点索引
    ) = 0;

    // 片元着色器：对每个光栅化后的片元调用一次
    virtual void fragmentShader(const VsOutput& input, FsOutput& output) = 0;

    // 工具函数：从 VBO 读取顶点属性
    math::vec4f getVector(/*...*/);
    // 工具函数：vec4 浮点颜色 → RGBA 字节颜色
    RGBA vectorToRGBA(const math::vec4f& v);
};
```

### DefaultShader — 默认实现

`DefaultShader`（`gpu/shader/defaultShader.h`）是本节的示例着色器：

- **顶点着色器**：应用 MVP 变换 `mProjection * mView * mModel * position`，将顶点变换到裁剪空间，并透传颜色和 UV
- **片元着色器**：直接将顶点颜色写入像素

```cpp
// 顶点着色器
VsOutput output;
output.mPosition = mProjectionMatrix * mViewMatrix * mModelMatrix * position;
output.mColor = color;
output.mUV = uv;

// 片元着色器
output.mPixelPos = (int)input.mPosition.x, (int)input.mPosition.y;
output.mColor = vectorToRGBA(input.mColor);
```

Uniform 变量（`mModelMatrix`、`mViewMatrix`、`mProjectionMatrix`）由 `main.cpp` 在每帧 `render()` 中更新。

---

## 管线数据结构

```cpp
// 顶点着色器输出 — 在管线各阶段之间传递
struct VsOutput {
    math::vec4f mPosition;  // 裁剪空间 / NDC / 屏幕坐标（随阶段变化）
    math::vec4f mColor;     // 顶点颜色（0.0-1.0 浮点）
    math::vec2f mUV;        // 纹理坐标
};

// 片元着色器输出 — 最终写入帧缓冲
struct FsOutput {
    math::vec2i mPixelPos;  // 屏幕像素坐标
    float      mDepth;      // 深度值
    RGBA       mColor;      // 最终颜色（0-255 字节）
};
```

---

## 与第 13 章的区别

| | 第 13 章 | 第 14 章 |
|---|---|---|
| 着色方式 | 无着色器概念 | 可编程 Shader（`vertexShader` / `fragmentShader`） |
| 渲染入口 | 仅清屏，无实际绘制 | `useProgram()` + `drawElement()` 完整管线 |
| 透视除法 | 无 | `(x,y,z)/w` 转换到 NDC |
| 屏幕映射 | 无 | `mScreenMatrix` 映射 NDC → 像素坐标 |
| FrameBuffer | 外部传入 buffer 指针 | GPU 自行分配和管理 |
| 渲染内容 | 空 | 绕 Y 轴旋转的彩色三角形 |

---

## 项目结构

```
14-绘制管线/
├── main.cpp                    # 入口：MVP 变换、渲染循环、Slint 集成
├── ui/
│   └── appwindow.slint         # Slint 窗口 + Image 元素
├── application/                # Application 单例、Image 纹理加载
├── gpu/
│   ├── gpu.cpp/h               # GPU 单例：管线调度、状态管理
│   ├── shader.h/cpp            # Shader 抽象基类
│   ├── shader/
│   │   └── defaultShader.h/cpp # DefaultShader 实现
│   ├── bufferObject.cpp/h      # 字节级缓冲存储（VBO/EBO）
│   ├── vao.cpp/h               # VAO 绑定状态
│   ├── frameBuffer.cpp/h       # 帧缓冲（RGBA 像素数组）
│   ├── raster.cpp/h            # 软件光栅化（直线、三角形）
│   └── dataStructures.h        # BindingDescription、VsOutput、FsOutput
├── math/                       # 自研数学库（向量、矩阵、变换）
├── global/base.h               # RGBA、常量、宏
└── assets/textures/            # 纹理资源
```

---

## 构建运行

```bash
# 从项目根目录构建
cmake -B build -G Ninja
cmake --build build --target softRenderer_14
./build/14-绘制管线/softRenderer_14

# 或在章节目录内单独构建
mkdir build && cd build
cmake ..
cmake --build .
./softRenderer_14
```

运行后窗口显示一个绕 Y 轴旋转的彩色三角形，演示完整的 Vertex Shader → Fragment Shader 管线。
