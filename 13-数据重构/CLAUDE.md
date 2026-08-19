# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

See also `AGENTS.md` for additional architecture notes, conventions, and build details.

## Build & Run

```bash
./build.sh          # chapter-local build + run (Ninja, configures Slint_DIR explicitly)
./build.sh -n       # compile only, don't run
./build.sh -c       # clean build/
./run.sh            # build from project root, then run
```

Two different build paths produce executables in different locations:
- `build.sh` → `./build/softRenderer_13`
- `run.sh` → `../../build/13-数据重构/softRenderer_13`

## Architecture

This is a **C++17 software rasterizer** with a **Slint** UI (not Win32), chapter 13 of a learn-opengl-slint series. It implements an OpenGL-style state machine for managing vertex data through VBO, VAO, and EBO abstractions.

```
main.cpp          — entry point, prepare() sets up VBO/VAO/EBO, render loop via slint::Timer at 16ms
app.slint         — 800x600 Window with pixelated Image fed by SharedPixelBuffer<Rgba8Pixel>
application/      — Application singleton (app), manages canvas framebuffer memory
gpu/              — GPU singleton (sgl), buffer objects, VAO state, framebuffer, rasterizer
  gpu.cpp         — genBuffer/bindBuffer/bufferData/vertexAttributePointer implementation
  bufferObject.cpp — raw byte buffer for GPU-side vertex data storage
  vao.cpp         — VAO binding state: maps binding location → {vboId, itemSize, stride, offset}
  frameBuffer.cpp — wraps the pixel buffer (RGBA), supports external or owned memory
  raster.cpp      — software rasterization pipeline
math/             — header-only vector/matrix library (column-major, OpenGL convention)
global/base.h     — RGBA struct (byte-per-channel, memory order matches Slint Rgba8Pixel),
                    buffer type constants ARRAY_BUFFER/ELEMENT_ARRAY_BUFFER
assets/           — texture images (goku.jpg, me.png)
```

## Key Patterns

- **Singletons via macros**: `#define app Application::getInstance()` and `#define sgl GPU::getInstance()` — available globally, used throughout.
- **RGBA memory layout matches Slint `Rgba8Pixel`** — enables direct `reinterpret_cast` from the canvas buffer to `Slint::Image`.
- **Buffer type constants**: `ARRAY_BUFFER = 0` (VBO), `ELEMENT_ARRAY_BUFFER = 1` (EBO), used as the first argument to `bindBuffer`/`bufferData`.
- **CMake sub-libraries** are suffixed with chapter number: `applicationLib_13`, `gpuLib_13`. Executable: `softRenderer_13`.
- **`file(GLOB_RECURSE)`** is used in sub-CMakeLists — re-run `cmake -B build` after adding new `.cpp` files.

## Code Conventions

- Classes: PascalCase. Members: `m` prefix (`mWidth`, `mBuffer`). Macros: `UPPER_SNAKE_CASE`. Type aliases: `vec3f`, `mat4f`.
- Headers: `#pragma once`. Raw `new`/`delete`, no smart pointers.
- Matrix storage: column-major, index `m[col * 4 + row]`.
- Color ranges: shader floats 0–1; framebuffer bytes 0–255.
- Legacy source comments are GBK-encoded — write new comments in English. Line endings: CRLF.

## No Tests

Verification is visual: run the program and observe the Slint window. Debug VAO state with `sgl->printVAO(vao)`.
