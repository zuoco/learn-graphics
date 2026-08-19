## Why

`gpu/dataStructures.h` 定义了软件渲染管线中数据流通的三种核心结构体 (`BindingDescription`, `VsOutput`, `FsOutput`)，目前文件中仅有零散的中文注释，缺乏对每个结构体字段含义、在管线中的角色、数据格式约定（浮点 vs 字节范围）的系统性说明。新贡献者阅读时无法快速理解各结构体之间的数据流关系。本次变更通过添加详细的中文注释来解决这一问题。

## What Changes

- 在 `gpu/dataStructures.h` 中为 `BindingDescription` 添加字段级注释，说明 VBO 读取规则
- 为 `VsOutput` 添加注释，说明顶点着色器输出语义及坐标空间变化（裁剪空间 → NDC → 屏幕映射）
- 为 `FsOutput` 添加注释，说明片段着色器输出格式及与帧缓冲的关系
- 添加文件级注释，概述三个结构体在完整绘制管线中的位置和数据流向

## Capabilities

### New Capabilities

- `gpu-struct-documentation`: 为 `gpu/dataStructures.h` 中的核心数据结构提供系统性的中文注释文档

### Modified Capabilities

<!-- 纯文档变更，不涉及功能修改 -->

## Impact

- 仅影响 `gpu/dataStructures.h`（添加注释，不修改任何代码逻辑）
- 无 API 变更，无破坏性变更
- 无依赖变更
