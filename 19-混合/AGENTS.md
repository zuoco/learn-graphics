# Repository Guidelines

Lesson 19 of a C++17 software-rasterizer series: a CPU-simulated GPU pipeline rendered through Slint, adding Alpha Blending (`BLENDING`).

## Project Structure & Module Organization

- `main.cpp` — application entry point: demo scene, render loop, and framebuffer upload to Slint.
- `gpu/` — software GPU pipeline and its `gpuLib_19` library.
- `application/` — image loading via `image.h`/`image.cpp` and bundled `stb_image.h` (builds `applicationLib_19`).
- `math/` — header-only templated math library (`vec3f`, `mat4f`, transforms).
- `global/base.h` — shared types and constants: `RGBA`, state enums (`CULL_FACE`, `DEPTH_TEST`, `BLENDING`).
- `ui.slint` — Slint UI definition; generated `ui.h` lands in `build/`.
- `assets/` — textures copied into `build/assets` at CMake configure time.
- `build/` — generated output; do not edit.

## Build, Test, and Development Commands

- `./build.sh` — configure, compile, and run in Debug mode.
- `./build.sh -b` — build only, without running.
- `./build.sh -r` — Release build; `./build.sh -c` — clean rebuild.
- Manual equivalent: `cmake -S . -B build && cmake --build build`.
- Headless run: `QT_QPA_PLATFORM=offscreen ./build/softRenderer_19`.

`build.sh` creates the `slint -> ../slint` symlink for the shared Slint SDK. Do not modify `../slint/`.

## Coding Style & Naming Conventions

- Use C++17 and tabs for indentation.
- PascalCase for classes, camelCase for functions, `m` prefix for members, UPPER_SNAKE for macros, and `f`/`i` suffixes for math aliases (`vec3f`, `mat4f`).
- The API intentionally mirrors OpenGL ES (`genBuffer`, `bindBuffer`, `drawElement`); `sgl` accesses the GPU singleton.
- `RGBA` storage order is BGRA (`mB`, `mG`, `mR`, `mA`).
- No formatter or linter is configured; match the surrounding code.
- Preserve existing line endings and encodings: several files use CRLF or GBK-era comments. Add ASCII/English comments in those files instead of mass-converting them.

## Testing Guidelines

There is no automated test framework; the CMake targets build binaries and libraries only. Verify changes visually by running `./build.sh` and comparing the overlapping-triangle scene with the expected output in `README.md`. For headless environments, use the offscreen command above.

## Commit & Pull Request Guidelines

No Git history is available in this checkout to infer local conventions, so use concise imperative commit messages (for example, `feat: add blending state`) and reference issue IDs where relevant. Pull requests should describe the change, list the affected pipeline stages, and include before/after screenshots for visual changes. Keep changes scoped to this lesson.
