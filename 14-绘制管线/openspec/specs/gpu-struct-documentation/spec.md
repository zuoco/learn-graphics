# gpu-struct-documentation

为 `gpu/dataStructures.h` 中的核心数据结构提供系统性的中文注释文档。

## Requirements

### Requirement: 文件级管线数据流概览注释

文件 `gpu/dataStructures.h` SHALL 在头文件顶部包含一段文件级注释，描述三个结构体在软件渲染管线中的位置和数据流向。

#### Scenario: 读者打开文件可立即了解结构体角色

- **WHEN** 开发者首次打开 `gpu/dataStructures.h`
- **THEN** 文件顶部的中文注释应概述 `BindingDescription`（VAO→Vertex Shader 输入描述）、`VsOutput`（Vertex Shader→光栅化传递）、`FsOutput`（Fragment Shader→FrameBuffer 输出）的角色
- **AND** 包含 ASCII 图展示数据流方向

### Requirement: BindingDescription 字段注释

`BindingDescription` 结构体中的每个字段 SHALL 有中文注释，说明其在 VBO 顶点属性读取中的作用。

#### Scenario: 读者理解 VBO 读取参数

- **WHEN** 开发者阅读 `BindingDescription` 结构体
- **THEN** `mVboId` 注释应说明该属性绑定到哪个 VBO
- **AND** `mItemSize` 注释应说明单个属性的分量数（如 vec3 为 3）
- **AND** `mStride` 注释应说明相邻顶点起始位置的字节间距
- **AND** `mOffset` 注释应说明该属性在单个顶点内的起始字节偏移

### Requirement: VsOutput 字段注释与坐标空间说明

`VsOutput` 结构体中的每个字段 SHALL 有中文注释，说明语义、数据格式和坐标空间约定。

#### Scenario: 读者理解顶点着色器输出的格式约定

- **WHEN** 开发者阅读 `VsOutput` 结构体
- **THEN** `mPosition` 注释应说明其为裁剪空间齐次坐标 `(x,y,z,w)`，并注明后续管线会原地修改为 NDC 及屏幕坐标
- **AND** `mColor` 注释应说明颜色范围为 `[0.0, 1.0]` 浮点数
- **AND** `mUV` 注释应说明其为纹理坐标

### Requirement: FsOutput 字段注释与帧缓冲写入约定

`FsOutput` 结构体中的每个字段 SHALL 有中文注释，说明语义及与 FrameBuffer 的交互方式。

#### Scenario: 读者理解片段着色器输出的格式约定

- **WHEN** 开发者阅读 `FsOutput` 结构体
- **THEN** `mPixelPos` 注释应说明其为整型屏幕像素坐标
- **AND** `mDepth` 注释应说明其为深度值（当前无深度缓冲，预留字段）
- **AND** `mColor` 注释应说明颜色使用 `RGBA` 结构（`byte`，范围 0~255）
