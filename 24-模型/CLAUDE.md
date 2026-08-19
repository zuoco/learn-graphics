# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

仓库级规则见 `../AGENTS.md`（章节独立性、命名风格、构建规范）。本文件只记录 24-模型 章节特有的事实。

## 本章是什么

CPU 软渲染器课程章节（C++17）：用 **assimp** 加载 3D 模型文件（glTF/FBX/OBJ），场景图遍历 + 每 mesh 独立 VAO/VBO/EBO，LightShader 光照渲染霸王龙。UI 已从 Slint **迁移到 Qt6/QML**（模板：`../23-光照`），`gpu/`、`math/`、`application/`（除 model 外）、`global/` 为渲染管线，勿动。

## 构建与运行

```bash
./build.sh                          # 一键：clean + configure(Ninja/clang/Debug) + build + install + run
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++
cmake --build build --parallel      # 增量编译
```

- 依赖：系统 Qt6 ≥ 6.10（QtQuick）与 assimp（pkg-config），无本地 SDK
- 父级构建：`cd .. && cmake -B build -G Ninja && cmake --build build --target softRenderer_24`（父级注册 01-24 全部章节；对 softRenderer_24 的 fontconfig 链接残留行无害，勿删目标名）
- 无显示环境验证：`QT_QPA_PLATFORM=offscreen ./build/softRenderer_24`；截屏可用 `Xvfb :99` + `import -display :99 -window root`
- 运行后：WASD 移动、**鼠标左键**拖拽（24 是左键，23 是右键，勿混）

## 架构大图

**渲染循环**（Qt 侧驱动，`ui/rendererbridge.cpp`）：
`RendererBridge`（QML_SINGLETON，QML_ELEMENT 宏 + `qt_add_qml_module(URI SoftRenderer24)` 构建期注册）持有 16ms QTimer → `tick()` → `camera->update()` + `render()`（main.cpp 的全局函数）→ 软渲染管线 → `FrameBuffer::mColorBuffer`（RGBA*）→ **memcpy** 进 `QImage::Format_RGBA8888`（两布局逐字节一致）→ `FrameView`（QQuickPaintedItem）`presentFrame()` 投递显示。

**QML 类型注册**：`main.cpp` 用 `engine.singletonInstance<RendererBridge*>(u"SoftRenderer24", ...)` 拿单例 + `loadFromModule("SoftRenderer24", "Main")`；QML 侧 `import SoftRenderer24`。三个名字必须一致。

**模型加载**（本章核心，`application/model.{h,cpp}`）：assimp（唯一系统动态库依赖，`CMakeLists.txt:19` pkg_check_modules）`ReadFile` + `Triangulate|FlipUVs|GenNormals` → `aiNode` 场景树递归（`processNode`，局部矩阵沿树累乘 `preMatrix × mLocalMatrix`）→ 每 mesh 提取顶点（交错 `Vertex{pos,normal,uv}` 32B）/`aiFace` 索引/漫反射纹理（含 glTF 嵌入式纹理 `GetEmbeddedTexture` 内存解码）。

**输入链路**：`Main.qml` 捕获 Keys/MouseArea → `RendererBridge` Q_INVOKABLE → `APP`（Application 单例）→ `Camera`（WASD 平移 + 拖拽 pitch/yaw）。

## 关键约定与坑（改代码前必读）

- **`math/mathFunctions.h:519` screenMatrix 的 y 斜率必须是负数**（NDC 上方 → 帧缓冲行 0）。曾为正导致渲染倒立（已修复），勿改回；同类"显示方向"问题优先怀疑这里。
- **帧拷贝保持 memcpy**，勿"优化"成 wrap `mColorBuffer` 的 QImage——下一帧渲染会写坏共享 buffer。
- **CMake 顺序**：assimp 的 `pkg_check_modules` 必须在 `add_subdirectory(application)` 之前（application/CMakeLists.txt 引用 `${ASSIMP_INCLUDE_DIRS}`）。
- 可执行名必须保留 `softRenderer_24`（父级 `target_link_libraries(... fontconfig)` 行锚定此名，改名父级构建报错）。
- 模型按 `getExecutableDir() + "/assets/..."` 解析（POST_BUILD 拷贝 assets 到可执行文件旁）；备选模型（Fist Fight B.fbx / backpack.obj）见 `main.cpp` `prepare()` 中注释。
- 光源参数、模型矩阵链（T×R×S，scale 0.1）在 `main.cpp` `transform()`/`prepare()`；相机交互在 `application/camera.cpp`。
- 部分源文件为 GBK/GB2312 编码 + CRLF（如 `math/mathFunctions.h` 乱码注释、`gpu/dataStructures.h`）——保持原编码，避免整文件重排。
- 章节课程要点见本目录 `README.md`。
