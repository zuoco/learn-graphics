# AGENTS.md

> This file provides context for AI coding agents working on this repository.
> The agent reader is assumed to know nothing about the project.

---

## Project Overview

This is **chapter 12 (12-顶点对象)** of a 24-chapter C++ software rasterizer project called `learn-opengl-slint`. The project implements a software GPU from scratch to teach graphics pipeline fundamentals, simulating OpenGL-style APIs without using any hardware graphics APIs (OpenGL, DirectX, Vulkan).

This chapter introduces **VBO (Vertex Buffer Object)** and **VAO (Vertex Array Object)** abstractions, separating vertex data storage from its layout description.

**Root Project:** `learn-opengl-slint` — a complete software rasterizer with 23 progressive chapters covering window creation, rasterization, textures, matrices, transforms, clipping, culling, depth testing, blending, lighting, cameras, and 3D model loading.

---

## Technology Stack

| Component | Technology |
|-----------|------------|
| Language | C++20 |
| Build System | CMake (minimum 3.12) |
| Build Tool | Ninja (recommended) |
| UI Framework | Slint C++ SDK v1.15.1 (Linux x86_64, pre-built, bundled) |
| Math | Custom templated math library (vectors, matrices, transforms) |
| Image Loading | stb_image (header-only, bundled) |
| Target Platform | Linux (x86_64) |

---

## Project Structure

```
12-顶点对象/
├── CMakeLists.txt              # Root CMake: defines executable softRenderer_12, copies assets
├── main.cpp                    # Entry point: creates GPU singleton, calls prepare()/render()
├── build.sh                    # Build script: configure + build + run
├── AGENTS.md                   # This file
├── CLAUDE.md                   # Claude Code quick reference
├── README.md                   # Chapter documentation
│
├── application/                # Windowing & platform layer
│   ├── CMakeLists.txt          # Builds applicationLib_12 static library
│   ├── application.h/cpp       # Application singleton (Slint window, frame display)
│   ├── image.h/cpp             # Image wrapper using stb_image
│   └── stb_image.h             # Third-party image loader
│
├── gpu/                        # Software GPU / rendering core
│   ├── CMakeLists.txt          # Builds gpuLib_12 static library
│   ├── gpu.h/cpp               # GPU singleton: surface init, VBO/VAO management
│   ├── frameBuffer.h/cpp       # Color buffer wrapper (RGBA)
│   ├── bufferObject.h/cpp      # VBO: raw byte storage (mBuffer + mBufferSize)
│   ├── vao.h/cpp               # VAO: maps binding index → BindingDescription
│   ├── dataStructures.h        # BindingDescription, VsOutput, FsOutput structs
│   └── raster.h/cpp            # Software rasterizer: Bresenham line, triangle fill
│
├── math/                       # Header-only math library
│   ├── math.h                  # Aggregates vector.h, matrix.h, mathFunctions.h
│   ├── vector.h                # Templated Vector2/3/4 with full operator overloads
│   ├── matrix.h                # Templated Matrix33/44 (column-major)
│   └── mathFunctions.h         # lerp, dot, cross, normalize, transforms
│
├── global/                     # Shared base definitions
│   └── base.h                  # Common includes, RGBA struct, PI, macros
│
├── ui/                         # Slint UI definition
│   └── app.slint               # Window component with render-image property
│
└── assets/
    └── textures/               # Sample images (goku.jpg, me.png)
```

---

## Build Instructions

### Prerequisites

- CMake >= 3.12
- C++20 compiler (Clang/Clang++ recommended)
- Ninja build tool
- Slint SDK dependencies (bundled at `../slint/`)

### Build Commands

**Recommended: Build from project root**
```bash
cd ..
./build.sh -t softRenderer_12    # Build only this chapter
./build.sh                        # Build all 23 chapters
```

**Standalone build from this directory:**
```bash
./build.sh                        # Configure + build + run (default)
./build.sh -n                     # Build only, no run
./build.sh -c                     # Clean build/ and rebuild
./build.sh -d                     # Debug build
./build.sh -j 8                   # Custom parallel job count
```

**Manual build:**
```bash
cmake -B build -G Ninja -DSlint_DIR=../slint/lib/cmake/Slint
cmake --build build -j$(nproc)
```

**Build output:** `build/softRenderer_12`

**Important:** When building standalone, you must specify `-DSlint_DIR` to point to the Slint SDK location. The `build.sh` script handles this automatically.

---

## Runtime Architecture

### Entry Point (`main.cpp`)

1. Creates `Application` singleton (`app`) and initializes Slint window
2. Creates `GPU` singleton (`sgl`) and initializes framebuffer
3. Calls `prepare()` to create/delete VBO and VAO (demonstration only)
4. Starts render timer at 16ms intervals (~60fps)
5. Runs Slint event loop

### Main Loop

```
main.cpp
  ↓
app->initApplication(WIDTH, HEIGHT)   # Create Slint window
  ↓
sgl->initSurface(WIDTH, HEIGHT)       # GPU: allocate framebuffer
  ↓
prepare()                             # Create/delete VBO/VAO (demo)
  ↓
slint::Timer @ ~16ms (60fps)
  ↓
frameUpdate() → render()              # Each frame
  ↓
GPU framebuffer → slint::SharedPixelBuffer<slint::Rgba8Pixel>
  ↓
app->updateRenderImage(image)         # Display in Slint window
```

### Key Singletons

- **`sgl`** → `GPU::getInstance()`: Software GPU singleton managing rendering state
- **`app`** → `Application::getInstance()`: Application singleton managing Slint window

### GPU Layer

- `GPU` manages framebuffer, VBOs, and VAOs
- `FrameBuffer` wraps RGBA color buffer
- `BufferObject` is raw byte storage (VBO)
- `VertexArrayObject` stores `BindingDescription` maps (how to interpret VBO data)
- `Raster` provides line and triangle rasterization with barycentric interpolation

### Math Layer

- Custom templated vectors (`vec2f`, `vec3f`, `vec4f`, `vec2i`, `vec3i`, `vec4i`)
- Custom templated matrices (`mat3f`, `mat4f`) in **column-major** order
- Transformation functions: `scale`, `translate`, `rotate`, `orthographic`, `perspective`, `screenMatrix`

---

## Key Concepts in This Chapter

### VBO (Vertex Buffer Object)

Raw byte buffer on the "GPU" side. Stores vertex data (positions, colors, UVs) but has no knowledge of the data layout.

```cpp
class BufferObject {
    byte*   mBuffer;      // Raw byte data
    size_t  mBufferSize;  // Size in bytes
};
```

### VAO (Vertex Array Object)

Describes how to interpret VBO data via a map of `BindingDescription` entries:

```cpp
struct BindingDescription {
    uint32_t mVboId;    // Which VBO to read from
    size_t   mItemSize; // Components per attribute (e.g. vec3 → 3)
    size_t   mStride;   // Bytes per full vertex
    size_t   mOffset;   // Byte offset within vertex
};

class VertexArrayObject {
    std::map<uint32_t, BindingDescription> mBindingMap;
};
```

### GPU API Additions

```cpp
uint32_t sgl->genBuffer();              // Create VBO, returns ID
void     sgl->deleteBuffer(id);         // Destroy VBO
uint32_t sgl->genVertexArray();         // Create VAO, returns ID
void     sgl->deleteVertexArray(id);    // Destroy VAO
```

---

## Code Style and Conventions

### Naming

- **Classes**: `PascalCase` (`Application`, `BufferObject`, `VertexArrayObject`)
- **Member variables**: `m` prefix + `PascalCase/camelCase` (`mWidth`, `mColorBuffer`, `mBindingMap`)
- **Functions**: `PascalCase` (`initSurface`, `genBuffer`, `deleteVertexArray`)
- **Macros/Constants**: `UPPER_SNAKE_CASE` (`PI`, `DEG2RAD`)
- **Type aliases**: `lowercase` with suffix (`vec2f`, `mat4f`)

### Singleton Pattern

Both `Application` and `GPU` are singletons accessed via macros:
- `app` → `Application::getInstance()`
- `sgl` → `GPU::getInstance()`

**Always use these macros** — never call `getInstance()` directly.

### Memory Management

Raw `new`/`delete` is used throughout. No smart pointers.

### Headers

Use `#pragma once` for include guards.

### Matrices

Stored in **column-major** layout (OpenGL convention).
- `Matrix44` indices: `m[col * 4 + row]`

### Color Format

`RGBA` struct is defined as `{ byte mR, mG, mB, mA }` in memory, compatible with Slint `Rgba8Pixel`.

### Coordinate System

- **3D coordinates**: Right-handed; screen origin at **bottom-left**; UV origin at **bottom-left**
- **Color range**: shaders use float `0.0–1.0`; framebuffer stores byte `0–255`
- **Y-axis flip**: When copying framebuffer to Slint's `SharedPixelBuffer`, Y must be flipped: `srcY = height - 1 - y`

### Encoding

Source files contain Chinese comments in **GBK/GB2312 encoding**. Some may appear garbled in UTF-8 environments. Prefer preserving existing comments or adding new ones in English to avoid encoding issues.

### Line Endings

CRLF (`\r\n`) line endings are used throughout.

---

## Testing

There is **no automated test suite** in this project. It is a graphics tutorial project where correctness is verified visually by running the executable and observing the rendered output.

To verify changes:
1. Build the project: `./build.sh`
2. Run `build/softRenderer_12`
3. Visually inspect the Slint window output (should show black background in this chapter)

---

## Assets and Resources

- **Textures:** Located in `assets/textures/`
  - `goku.jpg`
  - `me.png`
- The build system copies `assets/` into the CMake binary directory automatically
- `stb_image` is used to load images with `stbi_set_flip_vertically_on_load(true)` and R/B channel swap

---

## Notes for Agents

1. **This is chapter 12 only:** This chapter demonstrates VBO/VAO creation and deletion but has **no actual rendering yet** (no shader system, no draw calls, no EBO). These are introduced in later chapters (13+).

2. **No Win32 API:** This chapter uses Slint for windowing, not Win32. Do not introduce `Windows.h`, `wWinMain`, or GDI.

3. **Slint SDK:** The `slint/` directory is located at the project root (`../slint/`). It is precompiled and `.gitignored`. The `build.sh` script automatically sets `-DSlint_DIR` to the correct location.

4. **Subdirectory CMakeLists:** Both `application/CMakeLists.txt` and `gpu/CMakeLists.txt` use `file(GLOB_RECURSE)` to collect source files. After adding a new `.cpp` file, you **must** re-run `cmake -B build` or the file won't be compiled.

5. **Slint UI Integration:** The `app.slint` file defines a simple window with a `render-image` property. The `Application` class uses `slint_target_sources()` to compile the UI and provides `updateRenderImage()` to display the framebuffer.

6. **Math Library:** The math library is functional but minimal. It does not use SIMD or external libraries like GLM. All matrix/vector operations are implemented from scratch for educational purposes.

7. **Rasterizer:** The current rasterizer implements:
   - Bresenham's line algorithm (`rasterizeLine`)
   - Triangle rasterization via cross-product edge tests (`rasterizeTriangle`)
   - Barycentric interpolation for color and UV attributes

8. **Chapter Context:** This chapter is part of a 24-chapter progressive tutorial. The architecture evolves across chapters. Chapter 24 (`24-模型`) is the most feature-complete and best reference for understanding the full architecture.

9. **Build from Root:** Always prefer building from the project root directory to avoid Slint SDK path issues. If building standalone, use the provided `build.sh` script which handles the `-DSlint_DIR` flag automatically.

---

## Common Pitfalls

- **`file(GLOB_RECURSE)` in CMake:** After adding new `.cpp` files to `application/` or `gpu/`, re-run `cmake -B build` or the files won't be compiled.
- **Slint SDK Location:** The `slint/` directory must exist at the project root (`../slint/`). The `build.sh` script checks for this and will error if not found.
- **GBK Encoding:** Historical source comments use GBK/GB2312 encoding. Editing these files in UTF-8-only editors may corrupt the comments. Prefer preserving existing comments or adding new ones in English.
- **No Actual Rendering:** This chapter only demonstrates VBO/VAO creation/deletion. The render loop only clears the framebuffer. Actual rendering (shaders, draw calls, EBO) is introduced in chapters 13+.
- **Chapter Isolation:** Each chapter is independent. Changes to this chapter do not affect other chapters.
