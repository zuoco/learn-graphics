# 13-数据重构

本章对 GPU 状态管理进行**数据结构重构**，将第 12 章的 VBO/VAO 概念扩展为完整的 OpenGL 风格状态机，并新增 EBO（Element Buffer Object）支持。

## 学习目标

- 实现 OpenGL 风格的缓冲对象 API（genBuffer / bindBuffer / bufferData）
- 理解 **EBO（Element Buffer Object）** 如何通过索引减少重复顶点
- 将顶点数据**存储**（VBO/EBO）与**布局描述**（VAO）彻底分离
- 建立 GPU 单例状态机，管理 VAO、VBO、EBO 之间的绑定关系

EBO 是一个专门用来存储`“顶点索引”`的 `GPU 缓冲区`，它的核心作用是告诉 GPU 以什么顺序去连接 VBO 里的顶点，从而构成三角形。

## 核心 API

本章在 GPU 单例中实现了完整的缓冲管理接口：

```cpp
// === 缓冲对象（VBO / EBO） ===
uint32_t sgl->genBuffer();                                      // 生成缓冲句柄
sgl->bindBuffer(ARRAY_BUFFER, vbo);                            // 绑定为顶点缓冲
sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, ebo);                    // 绑定为索引缓冲
sgl->bufferData(ARRAY_BUFFER, size, data);                      // 上传数据
sgl->deleteBuffer(bufferID);                                   // 删除缓冲

// === 顶点数组对象（VAO） ===
uint32_t sgl->genVertexArray();                                // 生成 VAO 句柄
sgl->bindVertexArray(vao);                                     // 绑定 VAO
sgl->vertexAttributePointer(location, components, stride, offset); // 描述顶点属性布局
sgl->deleteVertexArray(vaoID);                                 // 删除 VAO

// === 调试 ===
sgl->printVAO(vao);                                            // 打印 VAO 绑定状态
```

## 关键数据结构

### BindingDescription — 顶点属性描述

```cpp
struct BindingDescription {
    uint32_t mVboId{ 0 };    // 从哪个 VBO 中读取数据
    size_t   mItemSize{ 0 }; // 每个顶点属性的分量数（1/2/3/4）
    size_t   mStride{ 0 };   // 连续顶点之间的字节偏移（步长）
    size_t   mOffset{ 0 };   // 从 VBO 起始位置的字节偏移
};
```

### GPU 状态机

```
┌─────────────────────────────────────────────┐
│                    GPU                       │
│                                              │
│  mCurrentVAO ────── 当前绑定的 VAO           │
│  mCurrentVBO ────── 当前绑定的 ARRAY_BUFFER  │
│  mCurrentEBO ────── 当前绑定的 ELEMENT_ARRAY │
│                                              │
│  mBufferMap ─────── 句柄 → BufferObject      │
│  mVaoMap ────────── 句柄 → VertexArrayObject │
└─────────────────────────────────────────────┘
```

- `bindBuffer` 设置 `mCurrentVBO` / `mCurrentEBO`
- `bindVertexArray` 设置 `mCurrentVAO`
- `vertexAttributePointer` 将 `mCurrentVBO` + 布局描述 写入当前绑定的 VAO 中

## 使用示例

`main.cpp` 的 `prepare()` 演示了完整流程——为一个三角形分别创建位置、颜色、UV 三个 VBO 和一个 EBO：

```cpp
void prepare() {
    float positions[] = { -0.5f, -0.5f, 0.0f,  -0.5f, 0.5f, 0.0f,  0.5f, -0.5f, 0.0f };
    float colors[]    = {  1.0f,  0.0f, 0.0f, 1.0f,  0.0f, 1.0f, 0.0f, 1.0f,  0.0f, 0.0f, 1.0f, 1.0f };
    float uvs[]       = {  0.0f,  0.0f,  0.0f, 1.0f,  1.0f, 0.0f };
    uint32_t indices[] = { 0, 1, 2 };

    // 1. 创建 EBO
    ebo = sgl->genBuffer();
    sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, ebo);
    sgl->bufferData(ELEMENT_ARRAY_BUFFER, sizeof(indices), indices);

    // 2. 创建 VAO
    vao = sgl->genVertexArray();
    sgl->bindVertexArray(vao);

    // 3. 位置 VBO → location=0，每个顶点 3 个 float
    auto positionVbo = sgl->genBuffer();
    sgl->bindBuffer(ARRAY_BUFFER, positionVbo);
    sgl->bufferData(ARRAY_BUFFER, sizeof(positions), positions);
    sgl->vertexAttributePointer(0, 3, 3 * sizeof(float), 0);

    // 4. 颜色 VBO → location=1，每个顶点 4 个 float
    auto colorVbo = sgl->genBuffer();
    sgl->bindBuffer(ARRAY_BUFFER, colorVbo);
    sgl->bufferData(ARRAY_BUFFER, sizeof(colors), colors);
    sgl->vertexAttributePointer(1, 4, 4 * sizeof(float), 0);

    // 5. UV VBO → location=2，每个顶点 2 个 float
    auto uvVbo = sgl->genBuffer();
    sgl->bindBuffer(ARRAY_BUFFER, uvVbo);
    sgl->bufferData(ARRAY_BUFFER, sizeof(uvs), uvs);
    sgl->vertexAttributePointer(2, 2, 2 * sizeof(float), 0);

    // 6. 解绑
    sgl->bindVertexArray(0);
}
```

## 项目结构

```
13-数据重构/
├── main.cpp                # 入口：prepare() 配置 VBO/VAO/EBO，render() 清屏
├── app.slint               # Slint UI：800×600 窗口，pixelated 渲染
├── application/            # Application 单例，画布帧缓冲管理
├── gpu/                    # GPU 核心
│   ├── gpu.cpp/h           # GPU 单例，VBO/VAO/EBO 状态机
│   ├── bufferObject.cpp/h  # 字节级缓冲存储（VBO/EBO 底层）
│   ├── vao.cpp/h           # VAO 绑定状态：binding → BindingDescription
│   ├── frameBuffer.cpp/h   # 帧缓冲包装（RGBA 像素缓冲）
│   ├── raster.cpp/h        # 软件光栅化（直线、三角形）
│   └── dataStructures.h    # BindingDescription、VsOutput、FsOutput
├── math/                   # 头文件数学库（向量、矩阵）
├── global/base.h           # RGBA 结构体、ARRAY_BUFFER/ELEMENT_ARRAY_BUFFER 常量
└── assets/                 # 纹理资源
```

## 与第 12 章的区别

| | 第 12 章 | 第 13 章 |
|---|---|---|
| VBO 管理 | Application 直接持有 | GPU 单例集中管理（mBufferMap） |
| API 风格 | 手动 `new BufferObject` | OpenGL 风格 gen/bind/bufferData |
| VAO | 手动 set | bindVertexArray + vertexAttributePointer 状态机 |
| EBO | 不支持 | 完整支持（ELEMENT_ARRAY_BUFFER） |
| 入口 | Win32 wWinMain | Slint main() |

## 构建运行

```bash
./build.sh       # 配置 + 编译 + 运行
./build.sh -n    # 仅编译
./build.sh -c    # 清理构建目录

# 从项目根构建
cmake --build build --target softRenderer_13
./build/13-数据重构/softRenderer_13
```
