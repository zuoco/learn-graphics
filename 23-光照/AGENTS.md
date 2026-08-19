# Repository Guidelines

This guide covers the structure, workflow, and conventions for contributing to this CPU-based software renderer (C++17 + Qt 6 Quick/QML).

## Project Structure & Module Organization

- `main.cpp` — program entry point; creates the Qt application and QML engine, then starts the renderer.
- `ui/main.qml` — QML window that displays the framebuffer and forwards keyboard/mouse input.
- `ui/rendererbridge.{h,cpp}` — Qt bridge: a 16 ms `QTimer` drives `camera->update()` and `render()`, converts the BGRA framebuffer to an RGBA `QImage`, and exposes input methods to QML.
- `ui/qmldir` — QML module declaration (`Main 1.0 main.qml`).
- `application/` — window/input abstraction (`Application`), first-person `Camera`, and `Image` loading via stb_image.
- `gpu/` — software rendering pipeline: the `GPU` scheduler, `FrameBuffer`, buffers/VAO, `Raster`, `Clipper`, `Texture`, and shaders under `gpu/shader/`.
- `math/` — template vector/matrix library (column-major storage).
- `assets/textures/` — textures (e.g. `goku.jpg`, `me.png`); copied into the build directory at CMake configure time.

There is currently no test suite or `tests/` directory.

## Build, Test, and Development Commands

```bash
./build.sh -c -b     # clean configure + build only
./build.sh           # build (if needed) and run
```

`build.sh` supports `-r/--release`, `-c/--clean`, `-b/--build-only`, and `-h/--help`. Manual equivalents:

```bash
mkdir -p build && cd build
cmake ..
cmake --build .
./softRenderer_23
```

Running requires a Linux graphical session (X11/Wayland) and system Qt 6 (Quick). The window is 1920×1080 and scales the 800×600 framebuffer; `smooth: false` keeps pixels crisp.

## Coding Style & Naming Conventions

- Use C++17. Existing files use tabs for indentation and CRLF line endings.
- Classes are `PascalCase`; functions are `camelCase`; members are prefixed with `m` (e.g. `mModelMatrix`); macros are `UPPER_SNAKE` (e.g. `DEPTH_TEST`).
- Source comments are Chinese; match the language of surrounding code.
- No exceptions: validate arguments with `assert()`.
- Shaders compute colors as 0.0–1.0 floats; `FsOutput` and `FrameBuffer` use 0–255 bytes. `RGBA` is stored as B-G-R-A in memory.
- No formatter or linter is configured; keep new code consistent with nearby files.

## Testing Guidelines

No automated testing framework is in place. Validate changes by:

- building successfully;
- running the app and confirming the textured, lit cube renders correctly;
- exercising WASD movement and right-drag mouse look.

If you add tests, place them in a `tests/` directory, register them with CTest, and prioritize unit tests for `math/`, `Clipper`, and `Raster` over GUI-dependent integration tests.

## Commit & Pull Request Guidelines

This directory is not currently a Git repository, so there is no commit history to follow. When versioning is added, use conventional, imperative commit subjects:

```
feat: migrate UI from Slint to Qt Quick
fix: correct mouse look direction
```

Pull requests should include a summary of the change, how it was verified, and screenshots for any visual or rendering change. Link related issues when they exist.
