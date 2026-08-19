# AGENTS.md — 13-数据重构

Chapter 13 of the learn-opengl-slint software rasterizer. Refactors GPU state management into VBO/VAO/EBO buffer objects with OpenGL-style bind/upload API.   

仅限当前目录

## Build & Run

Two scripts, both compile and run by default:

```bash
./build.sh          # standalone build (configures with -DSlint_DIR to project root)
./build.sh -n       # compile only, don't run
./build.sh -c       # clean build/

./run.sh            # builds from project root, then runs
```

**Two different build paths** — they produce executables in different locations:
- `build.sh` → chapter-local build → `./build/softRenderer_13`
- `run.sh` → project root build → `../../build/13-数据重构/softRenderer_13`

Both use **Ninja** generator. `build.sh` passes `-DSlint_DIR` explicitly; `run.sh` relies on the root CMakeLists.txt's `find_package(Slint)`.

## Key fact: Slint, not Win32

This chapter has been **fully migrated to Slint**. Despite what older docs say:
- Entry point is `int main()` (not `wWinMain`)
- Window is `AppWindow::create()` from `app.slint` (not Win32 `CreateWindow`)
- Render loop uses `slint::Timer` at 16ms, writing to `SharedPixelBuffer<Rgba8Pixel>`
- No `Windows.h`, no GDI, no DIBSection

## Architecture

- `main.cpp` — entry, `prepare()` sets up VBO/VAO/EBO, `render()` clears framebuffer
- `app.slint` — Slint UI: 800x600 window with `framebuffer` image property, `image-rendering: pixelated`
- `application/` — `Application` singleton (`app`), canvas buffer management
- `gpu/` — `GPU` singleton (`sgl`), buffer objects, VAO, framebuffer, rasterizer
- `math/` — header-only vector/matrix library (column-major, OpenGL convention)
- `global/base.h` — RGBA struct, buffer type constants (`ARRAY_BUFFER`, `ELEMENT_ARRAY_BUFFER`)

Singletons: `#define app Application::getInstance()`, `#define sgl GPU::getInstance()`

## Sub-library naming

Static libs are suffixed with chapter number: `applicationLib_13`, `gpuLib_13`. Executable: `softRenderer_13`.

Sub-CMakeLists use `file(GLOB_RECURSE)` — **re-run `cmake -B build` after adding new `.cpp` files**.

## Code conventions

- Classes: PascalCase. Members: `m` prefix. Macros: `UPPER_SNAKE_CASE`. Type aliases: `vec3f`, `mat4f`.
- Headers: `#pragma once`. Raw `new`/`delete`, no smart pointers.
- Matrix: column-major, index `m[col * 4 + row]`.
- Colors: shader float 0–1; framebuffer byte 0–255; RGBA memory order matches Slint `Rgba8Pixel` (enables `reinterpret_cast` in main.cpp)
- Legacy source comments are GBK-encoded — write new comments in English.
- Line endings: CRLF.

## No tests

No unit tests. Verification is visual: run and observe the Slint window. Debug via `sgl->printVAO(vao)`.
