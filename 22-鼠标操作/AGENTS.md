# Repository Guidelines

This repository is a Slint + C++17 software-rendered graphics demo. A custom GPU/rasterizer pipeline renders a textured scene, and a camera responds to keyboard and mouse input. Keep contributions small and consistent.

## Project Structure & Module Organization

- `main.cpp` — entry point, event loop, and render state.
- `ui.slint` — Slint window that displays the renderer's framebuffer.
- `application/` — camera and image-loading code; built into `applicationLib_21`.
- `gpu/` — software renderer (GPU, rasterizer, shaders, clipper, textures), with shader subclasses in `gpu/shader/`; built into `gpuLib_21`.
- `math/` — header-only vector/matrix math in namespace `math` (`vec3f`, `mat4f`).
- `global/base.h` — shared types, constants, and key codes.
- `assets/textures/` — textures copied into the build directory at configure time.
- `build/` — generated artifacts; never edit or commit.

## Build, Test, and Development Commands

```bash
cmake -S . -B build -DSlint_DIR=<sdk>/lib/cmake/Slint
cmake --build build -j
./build/softRenderer
```

Configure, compile, then run. `CMakeLists.txt` defaults to a `slint/` SDK folder beside the repo; pass `Slint_DIR` explicitly when the SDK lives elsewhere. The checked-in `build/` was generated from a different source path — use a fresh build directory if configure complains.

Known issue: `main.cpp` includes `slint_image.h`, which newer Slint SDKs no longer expose at that path; update the include to match the installed SDK if a clean build fails.

## Coding Style & Naming Conventions

- C++17, `#pragma once`, tab indentation, braces on the same line. No formatter or linter is configured, so match the surrounding style.
- Classes: `PascalCase` (`Camera`, `GPU`); methods: `camelCase` (`getViewMatrix`); members: `m` prefix (`mViewMatrix`); constants/macros: `UPPER_SNAKE` (`KEY_W`, `DRAW_TRIANGLES`).
- Write comments in Chinese and keep them concise. Avoid wholesale reformatting: some files contain GBK-encoded comments and CRLF line endings.

## Testing Guidelines

No automated tests exist yet. Verify by rebuilding and running the demo: camera movement (W/A/S/D, right-button drag) and framebuffer rendering should behave correctly. Add future tests under `tests/` and register them in the top-level `CMakeLists.txt`.

## Commit & Pull Request Guidelines

The repository has no Git history yet (its `.git` directory is empty). When Git is initialized, use short imperative summaries prefixed by type — `feat:`, `fix:`, `docs:`, `refactor:` — e.g. `fix(camera): correct pitch direction`. Pull requests should explain what changed and why, link related issues, and include a screenshot for any visual change.

## Agent-Specific Instructions

AI agents should make minimal, scoped edits, verify the project builds, and never modify `build/`.
