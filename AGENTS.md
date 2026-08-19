# Repository Guidelines

This repository is a C++ software rasterizer that simulates an OpenGL-style GPU pipeline in software, using Slint for windowing. It is organized as self-contained lesson chapters; keep changes scoped to one chapter.

## Project Structure & Module Organization

- Numbered directories `01-窗口` … `24-模型` are independent chapters. Each contains `main.cpp`, a chapter `CMakeLists.txt`, `ui/` (Slint markup), `math/` (header-only math), `gpu/` (software pipeline), `application/` (windowing, camera, image loading), `global/base.h`, and optional `assets/` (copied into the build directory).
- The root `CMakeLists.txt` builds all chapters; executables install to `install/bin/` as `softRenderer_NN` (e.g. `softRenderer_21`).
- `build/`, `install/`, and `.cache/` are generated artifacts; `slint/` is a prebuilt SDK. Never edit or commit these.
- Chapter-local `AGENTS.md` files describe per-chapter quirks; read the relevant one before changing a chapter.

## Build, Test, and Development Commands

```bash
cmake -B build -G Ninja      # configure all chapters
cmake --build build          # compile
cmake --install build        # copy executables to install/bin/
cmake --build build --target softRenderer_12   # build one chapter only
```

Chapters with `build.sh` (e.g. `cd 21-相机 && ./build.sh`) configure, build, and run with the correct `Slint_DIR`; pass `-b` to build without running.

## Coding Style & Naming Conventions

- Classes `PascalCase` (`FrameBuffer`), functions `camelCase` (`drawElement`), members `m`-prefixed (`mModelMatrix`), macros/constants `UPPER_SNAKE_CASE`.
- Matrices are column-major (`m[col * 4 + row]`); transform order is `P * V * M`.
- Use the singletons `sgl` (`GPU::getInstance()`) and `app` (`Application::getInstance()`).
- Keep Chinese comments concise. Some files use GBK/GB2312 encoding and CRLF endings — preserve them and avoid wholesale reformatting.
- No formatter or linter is configured; match the surrounding style. Use C++17 (some chapters use C++20) and `#pragma once` in headers.

## Testing Guidelines

No automated test suite exists; verify rendering visually. Chapters 04 and 11 include standalone math test executables (`testMath_04`, `testMatrix_11`) — run `./build/testMath_04`. Name new tests `testXxx_NN` and register them in the chapter's `CMakeLists.txt`.

## Commit & Pull Request Guidelines

The repository has no Git history yet (`.git` is empty), so use short imperative Conventional Commits, e.g. `feat(camera): add mouse-look` or `fix(gpu): correct depth compare`. Pull requests should state what changed and why, link related issues, and include a screenshot for any visual change.

## Agent-Specific Instructions

Make minimal, scoped edits; verify the chapter builds and runs; never modify `build/`, `install/`, or `slint/`. If a chapter uses `file(GLOB_RECURSE)`, re-run CMake configure after adding `.cpp` files so they are picked up.
