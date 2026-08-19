# AGENTS.md — 11-空间变换

> 仅限 `11-空间变换/` 章节。本章实现软件光栅化器的 MVP 变换。

## Build & Run

```bash
cmake -B build -S .
cmake --build build --target softRenderer_11
cmake --build build --target testMatrix_11
./build/softRenderer_11
./build/testMatrix_11
```

- 目标名是 `softRenderer_11` 和 `testMatrix_11`，不是 `softRenderer`/`testMatrix`。
- 本目录独立构建时，`CMAKE_SOURCE_DIR` 指向本章目录，CMake 找不到 `slint/`。建议从项目根目录统一构建，或在本章目录创建 `slint/` 符号链接。
- 本目录 `CMakeLists.txt` 没有固定编译器；根项目用 Clang，独立构建可能用 GCC。
- C++20 / CMake 3.21+。

## Architecture & Entry Points

- `main.cpp` 是入口；`slint::Timer` 每 16ms 调用 `render()`。
- `transform()` 计算 MVP 矩阵，然后 `sgl->drawTriangle()` 光栅化。
- 本章没有真正使用子库：`gpu/CMakeLists.txt` 和 `application/CMakeLists.txt` 存在但未被 `add_subdirectory`，源文件直接在根 `CMakeLists.txt` 中列出。
- `main.cpp` 加载了 `assets/textures/goku.jpg` 但从未调用 `sgl->setTexture(texture)`，因此三角形使用顶点颜色而非纹理。
- `cameraPos` 每帧递增 (`+= 0.01f`)，相机会持续后退，三角形会逐渐变小。

## Data Conventions (bugs waiting to happen)

- `RGBA` 内存布局是 **BGRA** (`mB, mG, mR, mA`)，但构造函数接收 `(r, g, b, a)` 并反转写入。
- 矩阵是 **列主序** (`m[col * 4 + row]`)，变换顺序 `P * V * M * pos`。
- 拷贝到 Slint 时需要 Y 轴翻转：`srcY = height - 1 - y`。

## Known Bugs / Quirks

- `math/mathFunctions.h` 中 `orthographic()` 把 `(1, 3)` 设置了两次，漏掉 `(2, 3)` 的 z 平移。
- `math/vector.h` 中 `Vector4::operator-` 试图用 4 个参数构造 `Vector3`，一旦使用会编译失败。
- `testMatrix_11` 只打印不断言，且不测试 `rotate`/`translate`/`perspective`/`inverse`。
