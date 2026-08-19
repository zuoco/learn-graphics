# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Context

This is chapter 12 of a 24-chapter C++ software rasterizer project. See the root `../CLAUDE.md` for project-wide conventions, dependency installation, and architecture overview.

This chapter introduces **VBO (Vertex Buffer Object)** and **VAO (Vertex Array Object)** abstractions, separating vertex data storage from its layout description.

## Build & Run

```bash
./build.sh          # configure + build + run (default)
./build.sh -n       # build only, no run
./build.sh -c       # clean build/ and rebuild
./build.sh -d       # Debug build
./build.sh -j 8     # custom parallel job count
```

Build output: `build/softRenderer_12`

**Standalone build caveat**: The `build.sh` sets `-DSlint_DIR` to the project-root `slint/` SDK. If running `cmake` manually from this directory, you must pass the same:
```bash
cmake -B build -G Ninja -DSlint_DIR=../../slint/lib/cmake/Slint
```

Or build from the project root instead:
```bash
cmake --build build --target softRenderer_12
```

## Architecture (this chapter)

```
main.cpp              Entry point; creates GPU singleton, calls prepare()/render()
application/          Application singleton (Slint window, frame display)
  application.h/cpp   Window lifecycle, render image update
  image.h/cpp         stb_image wrapper
  stb_image.h         Bundled image loader
gpu/                  Software GPU core
  gpu.h/cpp           GPU singleton: surface init, VBO/VAO management
  frameBuffer.h/cpp   RGBA color buffer
  bufferObject.h/cpp  VBO: raw byte storage (mBuffer + mBufferSize)
  vao.h/cpp           VAO: maps binding index → BindingDescription
  dataStructures.h    BindingDescription, VsOutput, FsOutput structs
  raster.h/cpp        Bresenham line + triangle rasterization with barycentric interpolation
math/                 Header-only math library
  vector.h            Vector2/3/4 templates
  matrix.h            Matrix33/44 templates (column-major)
  mathFunctions.h     lerp, dot, cross, normalize, transforms
global/
  base.h              RGBA struct, PI, macros, texture wrap enums
```

## Key Concepts in This Chapter

**VBO** (`BufferObject`): raw byte buffer on the "GPU" side. Stores vertex data (positions, colors, UVs) but has no knowledge of the data layout.

**VAO** (`VertexArrayObject`): describes how to interpret VBO data via a map of `BindingDescription` entries:

```cpp
struct BindingDescription {
    uint32_t mVboId;    // which VBO to read from
    size_t   mItemSize; // components per attribute (e.g. vec3 → 3)
    size_t   mStride;   // bytes per full vertex
    size_t   mOffset;   // byte offset within vertex
};
```

GPU API additions:
- `sgl->genBuffer()` / `sgl->deleteBuffer(id)` — VBO lifecycle
- `sgl->genVertexArray()` / `sgl->deleteVertexArray(id)` — VAO lifecycle

## Code Conventions

Same as root project — see `../CLAUDE.md`. Key points:
- Singleton macros: `sgl` = `GPU::getInstance()`, `app` = `Application::getInstance()`
- Members use `m` prefix (`mBuffer`, `mBindingMap`)
- Matrices are column-major: `m[col * 4 + row]`
- Source comments are in Chinese (GBK encoding); prefer English for new comments
- Memory: raw `new`/`delete`, no smart pointers
- `file(GLOB_RECURSE)` in subdirectory CMakeLists — re-run `cmake -B build` after adding `.cpp` files

## Limitations at This Stage

- No shader system yet (added in ch14)
- No EBO/IndexBuffer yet (added in ch13)
- No draw calls yet — only VBO/VAO creation and deletion
- The render loop currently only clears the framebuffer
