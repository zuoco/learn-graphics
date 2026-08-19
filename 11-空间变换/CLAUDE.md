# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this chapter.

## 本章概述

`11-空间变换` — 3D 空间变换章节。演示完整的 3D 渲染管线中的顶点变换流程：模型空间 → 世界空间 → 视图空间 → 裁剪空间 → NDC → 屏幕空间。核心内容是一个绕 Y 轴旋转的彩色三角形，通过 MVP 矩阵（Model-View-Projection）实现 3D 变换并投影到 2D 屏幕。

## 构建与运行

### 独立构建

```bash
cmake -B build -G Ninja -DSlint_DIR=<slint SDK 路径>/lib/cmake/Slint
cmake --build build -j$(nproc)
```

CMakeLists.txt 第 15 行硬编码了 `set(Slint_DIR "${CMAKE_SOURCE_DIR}/slint/lib/cmake/Slint")`，独立构建时 `CMAKE_SOURCE_DIR` 指向章节目录而非项目根目录，因此需要手动通过 `-DSlint_DIR` 覆盖。

或使用 CMakePresets：

```bash
cmake --preset clang-ninja
cmake --build --preset build-clang
```

### 运行

```bash
./build/softRenderer_11          # 3D 旋转三角形渲染窗口
./build/testMatrix_11            # 矩阵运算测试
```

### 依赖

```bash
sudo dnf install cmake clang pkg-config ninja-build
sudo dnf install freetype-devel fontconfig-devel
sudo dnf install libinput-devel libxkbcommon-devel systemd-devel gbm-devel libseat-devel
```

## 文件结构

```
.
├── CMakeLists.txt          # 独立 CMake 项目，C++20
├── CMakePresets.json       # clang-ninja / gcc-ninja 两组预设
├── main.cpp                # 程序入口 + 3D 变换管线的完整实现
├── testMatrix.cpp          # 矩阵运算手动测试
├── run.sh                  # 快速构建运行脚本
├── ui/
│   └── main.slint          # Slint UI 定义
├── global/
│   └── base.h              # RGBA 结构体、PI、DEG2RAD、纹理寻址模式常量
├── math/
│   ├── math.h              # 统一头文件（include vector + matrix + mathFunctions）
│   ├── vector.h            # Vector2/3/4 模板类 + vec2f/vec3f/vec4f 类型别名
│   ├── matrix.h            # Matrix33/44 模板类（列主序）+ mat3f/mat4f 类型别名
│   └── mathFunctions.h     # 向量运算 + 矩阵 transpose/inverse/scale/translate/rotate + orthographic/perspective/screenMatrix
├── gpu/
│   ├── gpu.h/cpp           # GPU 单例（宏 sgl），drawPoint/drawLine/drawTriangle，纹理采样
│   ├── frameBuffer.h/cpp   # 颜色缓冲（RGBA 数组）+ 深度缓冲
│   ├── raster.h/cpp        # 光栅化静态方法：直线、三角形、RGBA 插值、UV 插值
│   └── dataStructures.h    # Point 结构体（屏幕坐标 x/y + 颜色 + UV）
├── application/
│   ├── application.h/cpp   # Application 单例（宏 sglApp），窗口尺寸 800×600
│   ├── image.h/cpp         # stb_image 封装，纹理加载
│   └── stb_image.h         # 单头文件图像加载库
└── assets/
    └── textures/            # 纹理资源（CMake 自动拷贝到 build 目录）
```

## 核心架构

### 3D 顶点变换管线

`main.cpp` 中的 `transform()` 实现了完整的 MVP 管线，矩阵乘法采用列向量右乘（从右往左依次应用）：

```
屏幕坐标 = screenMatrix * perspectiveMatrix * viewMatrix * modelMatrix * 局部坐标
```

7 步变换流程：

1. **更新动画参数** — `angle += 0.01`, `cameraPos += 0.01`
2. **模型矩阵** — `math::rotate(identity, angle, Y轴)` 绕世界 Y 轴旋转
3. **视图矩阵** — `math::inverse(cameraModelMatrix)` 相机沿 Z 轴后退
4. **MVP 变换** — `perspectiveMatrix * viewMatrix * modelMatrix * pos` 得到裁剪空间齐次坐标
5. **透视除法** — 除以 `w`，进入 NDC `[-1, 1]³`
6. **屏幕映射** — `screenMatrix * ndcPos` 映射到 `[0, WIDTH]×[0, HEIGHT]`
7. **写入 2D 顶点** — 提取 x, y 像素坐标

### 主循环

```
main() → initSurface() → prepare() → Slint Timer @16ms →
  render() → transform() → clear() → drawTriangle() →
  getFrameBuffer() → Y轴翻转拷贝到 SharedPixelBuffer → set_frame_buffer()
```

### 关键全局状态

| 变量 | 类型 | 用途 |
|------|------|------|
| `p1, p2, p3` | `Point` | 屏幕空间三角形顶点（2D 坐标 + 颜色 + UV） |
| `pos1, pos2, pos3` | `vec4f` | 模型空间三角形顶点（齐次坐标，w=1） |
| `modelMatrix` | `mat4f` | 模型变换（旋转） |
| `viewMatrix` | `mat4f` | 视图变换（相机） |
| `perspectiveMatrix` | `mat4f` | 透视投影（fov=60°, near=0.1, far=100） |
| `screenMatrix` | `mat4f` | NDC → 屏幕像素映射 |
| `angle` | `float` | 绕 Y 轴旋转角度，每帧 +0.01 |
| `cameraPos` | `float` | 相机 Z 轴位置，每帧 +0.01 |

### 两个构建目标

| 目标 | 源文件 | 依赖 |
|------|--------|------|
| `softRenderer_11` | `main.cpp` + application/gpu 源文件 | Slint + Freetype + Fontconfig + libinput/xkbcommon/udev/gbm/libseat |
| `testMatrix_11` | `testMatrix.cpp` | 仅 math 头文件，无 Slint 依赖 |

## 代码约定

- **类型别名**：`vec2f`, `vec3f`, `vec4f`, `mat3f`, `mat4f`（`math` 命名空间，float 特化）
- **矩阵存储**：列主序（Column-major），`m[col * 4 + row]`；`set(col, row, val)` 先列后行；`getColum(n)` 返回第 n 列
- **单例宏**：`sgl` → `GPU::getInstance()`，`sglApp` → `Application::getInstance()`
- **颜色格式**：`RGBA` 结构体内存顺序 `mB, mG, mR, mA`（注意 B/G/R 排列）；着色器用浮点 0.0–1.0，帧缓冲用字节 0–255
- **Y 轴翻转**：拷贝帧缓冲到 Slint 时 `srcY = height - 1 - y`
- **坐标约定**：屏幕原点在左下角；UV 原点在左下角；右手 3D 坐标系
- **宏常量**：`PI`, `DEG2RAD(theta)`, `FRACTION(v)`, `TEXTURE_WRAP_REPEAT`(0), `TEXTURE_WRAP_MIRROR`(1)
- **错误处理**：`assert(false)` 终止（NDEBUG 下静默）
- **注释编码**：GBK，可能 UTF-8 下乱码；新增注释用英文
- **行尾符**：CRLF

## 数学库关键 API（`math::` 命名空间，使用前 `#include "math/math.h"`）

| 函数 | 说明 |
|------|------|
| `scale(m, x, y, z)` | 在矩阵 m 上叠加缩放 |
| `translate(m, x, y, z)` | 在矩阵 m 上叠加平移（沿局部基向量） |
| `rotate(m, angle, axis)` | 在矩阵 m 上叠加绕任意轴旋转 |
| `perspective(fovy, aspect, near, far)` | 构建对称透视投影矩阵 |
| `orthographic(l, r, b, t, n, f)` | 构建正交投影矩阵 |
| `screenMatrix(width, height)` | 构建 NDC→屏幕 映射矩阵 |
| `transpose(m)` | 矩阵转置 |
| `inverse(m)` | 逆矩阵（伴随矩阵法） |
| `dot(v1, v2)` / `cross(v1, v2)` / `normalize(v)` / `length(v)` | 向量运算 |

## GPU 关键 API（`GPU` 单例，通过 `sgl` 宏访问）

| 方法 | 说明 |
|------|------|
| `initSurface(w, h)` | 分配帧缓冲 |
| `clear()` | 清空颜色/深度缓冲 |
| `drawTriangle(p1, p2, p3)` | 光栅化三角形（重心坐标插值颜色+UV） |
| `drawLine(p1, p2)` | 光栅化直线（Bresenham） |
| `drawPoint(x, y, color)` | 绘制单像素 |
| `getFrameBuffer()` | 获取帧缓冲指针 |
| `setBlending(bool)` | 开关 Alpha 混合 |
| `setBilinear(bool)` | 开关双线性纹理过滤 |
| `setTexture(Image*)` | 绑定纹理 |
| `setTextureWrap(uint32_t)` | 设置纹理寻址模式 |

## 测试

无自动化测试框架。验证方式：

```bash
# 矩阵运算测试
cmake --build build --target testMatrix_11
./build/testMatrix_11

# 视觉验证：运行可执行文件，观察窗口中的 3D 旋转三角形
./build/softRenderer_11
```

## 注意事项

- CMakeLists.txt 使用 `file(COPY ./assets DESTINATION ${CMAKE_BINARY_DIR})` 将纹理资源拷贝到构建目录。修改 assets 后需重新 cmake。
- `testMatrix_11` 不依赖 Slint，可在无 Slint SDK 的环境中构建和运行。
- 本章无 shader 抽象、无 VAO/VBO、无裁剪、无背面剔除、无深度测试——这些在后续章节引入。
