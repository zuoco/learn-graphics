# Repository Guidelines

This is a C++17 software renderer (`softRenderer_20`) with a Slint-based UI, built with CMake. It simulates a GPU pipeline — framebuffer, rasterizer, clipper, and shaders — and displays the result in a window.

## Project Structure & Module Organization

- `main.cpp` — entry point; wires the renderer to the Slint UI.
- `gpu/` — renderer core: framebuffer, buffers, rasterizer, clipper, shaders, textures.
- `application/` — app helpers and image loading (stb_image).
- `math/` — vector and matrix utilities.
- `global/base.h` — shared types, constants, and macros.
- `ui/app.slint` — Slint UI definition.
- `assets/` — runtime textures, copied next to the binary at build time.
- `build/` — generated artifacts; keep out of version control.

## Build, Test, and Development Commands

- `cmake -S . -B build` — configure the project (Slint is expected under `./slint` via `CMAKE_PREFIX_PATH`).
- `cmake --build build -j` — compile everything.
- `./build/softRenderer` — run the renderer.

There are no automated tests or test targets yet.

## Coding Style & Naming Conventions

- Use C++17 and indent with tabs.
- Types are PascalCase (`GPU`, `RGBA`); functions and variables are camelCase (`getInstance`, `positionVbo`); member variables are prefixed `m` (`mWidth`); macros are UPPER_SNAKE (`PI`, `DEG2RAD`).
- File names are camelCase and mirror their main class (`frameBuffer.h`, `textureShader.cpp`).
- CMake targets use a `_20` suffix (`gpuLib_20`, `applicationLib_20`).
- Keep `gpu/` independent of `application/` for portability; use repo-root-relative includes like `#include "gpu/gpu.h"`.
- Comments appear in both Chinese and English; keep new ones clear and consistent.

## Testing Guidelines

No test framework is configured. Verify changes by building and running `./build/softRenderer`, checking rendering, textures, and UI behavior. If you add tests, place them next to the code they cover and use a descriptive `*_test.cpp` name.

## Commit & Pull Request Guidelines

The repository has no Git history yet, so use these conventions going forward:

- Write commit subjects in the imperative mood, under 72 characters (e.g., `gpu: fix UV clamping in textureShader`).
- Keep each commit focused on one logical change; use a scope prefix when helpful.
- For pull requests, describe the change and how you verified it, link any related issue, and include before/after screenshots for visual changes.

## Notes for Contributors

- Don't commit `build/` output or generated Slint files like `app.h`.
- When adding assets, preserve the copy step in the root `CMakeLists.txt` so textures reach the build output.
