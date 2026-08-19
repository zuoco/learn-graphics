## Context

The demo wires `ui.slint` pointer events directly into `Camera`: right-button
drag orbits the view and W/A/S/D moves the camera. The rendered model uses a global,
never-modified `modelMatrix`. The installed Slint SDK exposes
`PointerEventButton.left/middle`, `event.modifiers.control`,
`TouchArea.scroll-event`, and arrow keys as `Key.UpArrow` etc. in `FocusScope`
key events, so the new allowlist can be delivered through the existing UI file.

## Goals / Non-Goals

**Goals:**
- Implement exactly three mouse gestures (Ctrl + left-drag rotate, wheel zoom,
  middle-drag pan) plus W/A/S/D/arrow-key object panning, and ignore everything else.
- Use frame-rate-independent timing, quaternion rotation, and cursor-exact panning.
- Keep interaction state in C++ so the Slint file stays a thin event forwarder.

**Non-Goals:**
- FOV-based zoom, camera orbit, pivot-point rotation, object scaling, or selection.
- Deleting the camera's existing orbit/keyboard methods: they stay but are unwired.
- Rewriting the GPU or shader pipeline.

## Decisions

### 1. ObjectController owns position and quaternion rotation

Add `application/objectController.h/.cpp` (the application target already globs new
`.cpp` files). It holds `mPosition` (`math::vec3f`), `mRotation` (`math::quat`,
identity), rotate/pan drag flags, last mouse coordinates, a keyboard direction
bitmask, and the methods listed below. `getModelMatrix()` returns
`translate(identity, mPosition) * quatToMat4(mRotation)` so rotation stays around
the object's own origin and translation stays in world space.

### 2. Quaternion math module

Add header-only `math/quaternion.h` and include it from `math/math.h`. Define
`math::quat {x, y, z, w}` plus `quatIdentity()`, `quatFromAxisAngle(axis, angleRad)`,
`quatMul(a, b)` (Hamilton product), `quatNormalize(q)`, and `quatToMat4(q)` using the
standard rotation-matrix conversion. Using quaternions avoids gimbal lock and the
orthogonality drift of repeatedly multiplying matrices.

### 3. Rotation is incremental in camera space

Each `moved` event while rotating computes `dx`/`dy` and applies

`qYaw = quatFromAxisAngle(cameraUp, -dx * s)`

`qPitch = quatFromAxisAngle(cameraRight, dy * s)`

`mRotation = quatNormalize(quatMul(quatMul(qYaw, qPitch), mRotation))`

with `s = DEG2RAD(0.1)` radians per pixel. Drag right turns the visible face right;
drag up tips the visible top edge up. Camera basis comes from `Camera::getRight()`
and `getUp()`.

### 4. Middle-drag pan is unprojected to the object depth plane

`Camera::worldUnitsPerPixel(depth, viewportHeight)` returns
`2 * depth * tan(DEG2RAD(mFovY) / 2) / viewportHeight`. For each mouse delta:

`depth = dot(objectPosition - cameraPosition, cameraFront) + OBJECT_REFERENCE_DEPTH`

`mPosition += cameraRight * dx * scale + cameraUp * dy * scale`

`OBJECT_REFERENCE_DEPTH = 1.0` is the demo triangle's local z offset, so the scale
is measured at the rendered object's plane instead of at the object origin (which
starts on the camera plane and would otherwise give a zero scale). The vertical
sign uses `+dy` because this software renderer maps world +Y to the bottom of the
window: Slint's mouse y grows downward, so screen-up corresponds to `-cameraUp`.
The result is exact one-to-one cursor tracking on screen.

### 5. Keyboard pans with a dt-scaled screen-plane direction

ObjectController keeps a bitmask of up/down/left/right key state. `update(dt)` sums
the directions, normalizes the non-zero vector, and applies
`mPosition += speed * dt * direction` with `speed = 0.6` world units per second.
Up uses `-cameraUp` and down uses `+cameraUp` (left/right use `-cameraRight` /
`+cameraRight`) to compensate for the renderer's flipped Y axis, so the object
moves in the same direction the key points on screen. Key repeats are idempotent
because they only re-OR a bit.

### 6. Zoom is an exponential clamped dolly

`Camera::onWheelScroll(deltaY, target)` uses

`distance = clamp(distance * pow(0.85f, deltaY / 60.0f), 0.2f, 20.0f)`

`mPosition = target - mFront * distance`

with one notch approximated as 60 delta units and `deltaY > 0` for wheel-up. The
ratio form stays proportional to current distance; dolly keeps the projection
matrix fixed. The main scroll handler skips this call while
`objectController.isPanActive()` is true so pan and zoom never combine.

### 7. Real frame time replaces the fixed 16 ms assumption

The render timer keeps `std::chrono::steady_clock::time_point` of the previous tick,
computes `dt` in seconds (clamped to at most 0.1 s), and calls `camera->update()` and
`objectController->update(dt, ...)` before rendering. All continuous motion is
therefore frame-rate independent.

### 8. Slint forwards a strict allowlist

`ui.slint` exposes `mouse-rotate-pressed/released`, `mouse-pan-pressed/released`,
`mouse-scrolled(float, float)`, and `key-object-pressed/released(int)` callbacks:

- Left down with `event.modifiers.control` starts rotation; plain left down is
  ignored. Left up always dispatches rotate-released so Ctrl released early cannot
  leave a stuck state.
- Middle down/up dispatches pan pressed/released. Right-button events are dropped.
- `scroll-event` forwards deltas and returns `accept`; main.cpp decides whether
  panning suppresses zoom.
- Key pressed/released maps `w/W`, `s/S`, `a/A`, `d/D` and
  `Key.UpArrow/DownArrow/LeftArrow/RightArrow` to one direction code
  (0=up, 1=down, 2=left, 3=right).

Mode is captured at button press; changing Ctrl mid-drag does not switch modes until
the next press.

### 9. FocusScope receives programmatic initial focus

Slint routes `key-pressed`/`key-released` only to the item that currently has focus,
and a fresh window starts with no focused item, so the first keystrokes would be
dropped. `main.cpp` therefore calls, immediately after creating the window:

`ui->window().window_handle().set_focus_item(ui.into_dyn(), 1, true, slint::cbindgen_private::FocusReason::Programmatic)`

Item index `1` is the root window's first child FocusScope in the current
`ui.slint` tree. This makes W/A/S/D and the arrow keys work from the first frame
without requiring a mouse click; pointer clicks can still move focus as usual.

## Risks / Trade-offs

- Ctrl is sampled only at left-button press, so toggling Ctrl mid-drag keeps the old
  mode until release. → Document in comments; unconditional release clears state.
- macOS maps Command to `control`, so the rotate gesture is Command + left drag there.
- The 60-delta-units-per-notch approximation matches winit; other backends may use a
  different notch size and only affect zoom step size, not correctness.
- Zoom targets the object's current position, so after panning it dollies toward the
  panned location.
- Keyboard pan speed is fixed in world units; on-screen speed stays constant because
  the camera basis is orthogonal, but it is not depth-scaled like the cursor drag.
- The software renderer maps world +Y to the bottom of the window, opposite to
  Slint's screen y. Pan and keyboard translation compensate with an inverted
  vertical sign; the rotation pitch sign was verified against screen space and is
  already correct.
- The initial-focus call uses Slint's private window handle API and a hard-coded item
  index `1`. This is acceptable for the fixed demo layout but must be revisited if
  the `ui.slint` item order changes.
- Camera orbit/keyboard methods remain as unwired dead code to preserve the lesson
  material; comments will mark them as unused.

## Migration Plan

No data or external systems. The change is reversible by reverting the edited files.
Verification is a fresh configure/build with the installed SDK, then manual checks of
every allowlisted gesture and every ignored gesture.

## Open Questions

None that affect specs or tasks. Rotation sensitivity, keyboard speed, and the zoom
ratio are tunable constants that can be adjusted without changing the contract.
