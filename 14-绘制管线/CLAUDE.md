# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

See `AGENTS.md` for a comprehensive project overview, extended module descriptions, and migration history. This file focuses on commands and architecture essentials.

## Build & Run

**推荐方式（一键构建+运行）：**
```bash
./build.sh           # 配置 → 编译 → 运行
./build.sh -c        # 清理后重新编译运行
./build.sh -n        # 仅编译，不运行
./build.sh -d        # Debug 构建
```

**手动构建：**
```bash
mkdir build && cd build
cmake ..
cmake --build .
./softRenderer_14
```

- Binary name: `softRenderer_14` (note the `_14` suffix matching the chapter directory).
- Requires a Linux graphical environment (X11/Wayland).
- `build.sh` 自动检测项目根目录下的 `slint/` SDK 路径并传入 CMake。手动 cmake 时需要确保 `${CMAKE_SOURCE_DIR}/slint/` 下的 Slint SDK 存在。
- CMake auto-copies `assets/` to the build directory.

## Architecture (the big picture)

This is a **CPU software rasterizer** — it simulates the OpenGL graphics pipeline entirely in C++ without any GPU/API dependency. Think of `gpu/` as a miniature OpenGL driver running on the CPU.

### Pipeline flow (`GPU::drawElement` → `gpu/gpu.cpp`)

```
Vertex Shader → Perspective Division → Screen Mapping → Rasterization → Fragment Shader
```

1. **Vertex Shader** — runs the bound `Shader`'s `vertexShader()` on each vertex; outputs clip-space `vec4f` positions
2. **Perspective Division** — `(x,y,z)/w` → NDC
3. **Screen Mapping** — NDC `[-1,1]` → screen pixel coordinates
4. **Rasterization** — `Raster` generates per-pixel `VsOutput` fragments via barycentric interpolation (triangles) or Bresenham (lines)
5. **Fragment Shader** — runs `fragmentShader()` per fragment → final `FsOutput` written to `FrameBuffer`

### Key design decisions

- **OpenGL-like API surface**: `GPU` exposes `genBuffer`/`bindBuffer`/`bufferData`, `genVertexArray`/`bindVertexArray`/`vertexAttributePointer`, `useProgram`/`drawElement`/`clear` — deliberately mirroring OpenGL ES conventions.
- **No depth buffer**: `FrameBuffer` only has an `RGBA* mColorBuffer`. No Z-buffer exists, so occlusion is incorrect.
- **No clipping**: Vertices outside NDC are not clipped — rasterization of out-of-bounds triangles can index out of array bounds.
- **Column-major matrices**: `math::matrix.h` uses column-major storage. `math::perspective`, `math::orthographic`, `math::screenMatrix` match OpenGL conventions.
- **RGBA byte order is R,G,B,A**: Changed from Windows DIB format (B,G,R,A) to match Slint's `Rgba8Pixel`.

### Singleton globals

Two lazy singletons accessed via macros:
- `sgl` → `GPU::getInstance()` — the software GPU
- `app` → `Application::getInstance()` — application state (mostly width/height)

### Shader system

`Shader` (`gpu/shader.h`) is abstract: subclasses implement `vertexShader(bindingMap, bufferMap, index) → VsOutput` and `fragmentShader(VsOutput&, FsOutput&)`. Helper `getVector()` reads vertex attributes from bound VBOs; `vectorToRGBA()` converts float vec4→RGBA bytes. `DefaultShader` applies MVP transform + passes vertex color through.

### UI layer

`ui/appwindow.slint` defines a Slint window with an `Image` element. `main.cpp` runs a `slint::Timer` at ~60 FPS; each tick renders a frame, wraps `FrameBuffer` pixels into `slint::SharedPixelBuffer<slint::Rgba8Pixel>`, and pushes it to the UI.

## Code conventions

- Classes: PascalCase (`GPU`, `FrameBuffer`, `DefaultShader`)
- Members: `m` prefix (`mWidth`, `mColorBuffer`)
- Functions: PascalCase (`initSurface`, `drawElement`)
- Type aliases: lowercase suffix (`vec2f`, `mat4f` — defined in `math/math.h`)
- Memory: raw `new`/`delete`, no smart pointers
- Error handling: `assert(false)` for illegal states

## No tests

Validation is manual: build, run, visually inspect the Slint window showing a rotating colored triangle.
