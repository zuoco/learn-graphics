# Repository Guidelines

## Project Structure & Module Organization

This directory is a standalone C++17 CPU software-renderer chapter using Qt6/QML for its window and input layer. `main.cpp` initializes the renderer, camera, lighting, and model. Rendering and resource code is split into `application/` (camera, model loading, image decoding), `gpu/` (software GPU pipeline and shaders), `math/` (header-only vector and matrix helpers), and `ui/` (QML plus the C++ frame bridge). Runtime models and textures live under `assets/`; Assimp headers and libraries are vendored in `thirdParty/`. Treat `build/`, `install/`, and cache directories as generated output.

## Build, Test, and Development Commands

Install CMake, Ninja, Clang, Qt6 QtQuick (6.10 or newer), pkg-config, and Assimp first.

```bash
./build.sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++
cmake --build build --parallel
QT_QPA_PLATFORM=offscreen ./build/softRenderer_24
```

`build.sh` cleans, configures, builds, installs, and launches the demo. Use the direct CMake commands for incremental work. If a new `.cpp` file is added, rerun configure because the subprojects use `file(GLOB_RECURSE)`.

## Coding Style & Naming Conventions

Use the surrounding style: C++17, `#pragma once`, tabs in legacy C++ sources where already used, and no repository formatter or linter. Classes use `PascalCase`, functions use `camelCase`, and members use the `m` prefix (`mModelMatrix`). Keep matrices column-major and preserve existing GBK/CRLF files rather than reformatting them wholesale. QML identifiers follow Qt conventions.

## Testing Guidelines

No automated test suite is configured. Every change should at least pass `cmake --build build --parallel`; renderer or UI changes should also be checked with the executable and, where needed, `QT_QPA_PLATFORM=offscreen`. For visual changes, verify model orientation, texture loading, camera input, and frame presentation manually.

## Commit & Pull Request Guidelines

This checkout has no usable Git history, so follow short imperative Conventional Commit subjects such as `fix(model): handle embedded textures`. Keep changes scoped to this chapter. Pull requests should explain what changed and why, link related issues, list verification commands, and include a screenshot for visual changes.

## Architecture Notes

`RendererBridge` drives the timer, forwards QML input to `Application`/`Camera`, and copies each rendered `FrameBuffer` into `FrameView`. `Model` owns the scene tree and mesh resources; the default asset is `assets/model/dinosaur/source/Rampaging T-Rex.glb`. Preserve the executable name `softRenderer_24` and the `SoftRenderer24` QML module name because the parent build and QML registration depend on them.
