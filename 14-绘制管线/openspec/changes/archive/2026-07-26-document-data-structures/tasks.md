## 1. 添加注释

- [x] 1.1 在文件顶部添加文件级注释，包含 ASCII 管线数据流图和三个结构体角色概述
- [x] 1.2 为 `BindingDescription` 各字段添加中文注释（mVboId, mItemSize, mStride, mOffset）
- [x] 1.3 为 `VsOutput` 各字段添加中文注释（mPosition, mColor, mUV），标注坐标空间和数值范围
- [x] 1.4 为 `FsOutput` 各字段添加中文注释（mPixelPos, mDepth, mColor），标注数据格式约定

## 2. 验证

- [x] 2.1 编译验证：`./build.sh -n` 确认仅添加注释不影响编译
