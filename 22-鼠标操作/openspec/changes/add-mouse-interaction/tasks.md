## 1. Quaternion Math

- [x] 1.1 Add `math/quaternion.h` with `math::quat`, `quatIdentity`, `quatFromAxisAngle`, `quatMul`, `quatNormalize`, and `quatToMat4`, and include it from `math/math.h`
- [x] 1.2 Sanity-check the conversions: identity quaternion produces an identity matrix and a 90-degree rotation about Y maps +X toward -Z

## 2. Camera Support

- [x] 2.1 Store `mFovY` in `Camera` and add `getPosition()`, `getFront()`, `getRight()`, `getUp()`, and `getFovY()` getters
- [x] 2.2 Add `Camera::worldUnitsPerPixel(float depth, float viewportHeight)` using the tangent-based screen-plane scale
- [x] 2.3 Implement `Camera::onWheelScroll(float deltaY, const math::vec3f& target)` with the 0.85-per-notch exponential step and [0.2, 20] clamp
- [x] 2.4 Confirm `Camera::update()` rebuilds the view matrix so zoom takes effect every frame

## 3. Object Controller

- [x] 3.1 Add `application/objectController.h` with position, quaternion rotation, rotate/pan flags, last mouse coordinates, a keyboard direction bitmask, and the public methods below
- [x] 3.2 Implement rotate down/move/up handlers that compose camera-space quaternion increments with 0.1 degrees-per-pixel sensitivity converted to radians
- [x] 3.3 Implement pan down/move/up handlers that unproject pixel deltas at the object depth for one-to-one cursor tracking
- [x] 3.4 Implement key down/up handlers for the four direction bits and `update(float dt)` that applies the normalized direction at 0.6 units per second
- [x] 3.5 Implement `getModelMatrix()` as translation times rotation, plus `getPosition()` and `isPanActive()`

## 4. Event Forwarding in ui.slint

- [x] 4.1 Replace the camera mouse/key callbacks with `mouse-rotate-pressed/released`, `mouse-pan-pressed/released`, `mouse-scrolled`, and `key-object-pressed/released(int)`
- [x] 4.2 Rewrite `pointer-event`: left down with `event.modifiers.control` starts rotation, plain left down is ignored, middle down/up starts/ends pan, right events are dropped, and left up always ends rotation
- [x] 4.3 Add `scroll-event` that forwards `delta-x`/`delta-y` and returns `accept`
- [x] 4.4 Map `w/W`, `s/S`, `a/A`, `d/D`, and `Key.UpArrow/DownArrow/LeftArrow/RightArrow` to direction codes 0-3 in `key-pressed`/`key-released`

## 5. Wire main.cpp

- [x] 5.1 Replace the global `modelMatrix` with an `ObjectController` instance (add include and declaration) and use its matrix in `render()`
- [x] 5.2 Register the rotate, pan, scroll, and object key callbacks
- [x] 5.3 In the scroll handler, call `camera->onWheelScroll(deltaY, objectController.getPosition())` only when `!objectController.isPanActive()`
- [x] 5.4 Forward `mouse_moved` to `ObjectController::onMouseMove(x, y)` instead of the camera
- [x] 5.5 Compute real `dt` with `std::chrono::steady_clock` (clamped to 0.1 s) and call `camera->update()` then `objectController->update(dt)` before rendering

## 6. Verification

- [x] 6.1 Configure with the installed Slint SDK and build from a fresh build directory
- [ ] 6.2 Run and verify Ctrl + left-drag rotates the object; plain left drag and right drag have no effect
- [ ] 6.3 Verify wheel-up/wheel-down zoom with clamping, and wheel scrolling while middle-dragging does not zoom
- [ ] 6.4 Verify middle-drag pans the object one-to-one and stops on release
- [ ] 6.5 Verify W/A/S/D and all four arrow keys pan the object continuously while held, and the camera stays fixed
- [x] 6.6 Run `openspec validate add-mouse-interaction --strict --no-interactive` and confirm it passes

## 7. Screen Direction and Reference Depth Fix

- [x] 7.1 Change middle-drag pan to `mPosition += cameraRight * dx * scale + cameraUp * dy * scale` so the object follows the cursor on screen
- [x] 7.2 Invert keyboard vertical directions (up = `-cameraUp`, down = `+cameraUp`), keeping left/right unchanged
- [x] 7.3 Add `OBJECT_REFERENCE_DEPTH = 1.0` to the pan depth so middle-drag works from the initial camera/object position
- [x] 7.4 Re-run screen-space numeric checks and confirm drag-right moves the object right and drag-up moves it up on screen

## 8. Initial Keyboard Focus

- [x] 8.1 In `main.cpp`, give the FocusScope programmatic focus right after `AppWindow::create()` using `set_focus_item(ui.into_dyn(), 1, true, FocusReason::Programmatic)`
- [x] 8.2 Verify with the Slint testing backend that `w/W`, `a`, `s`, `d`, and all four arrow keys invoke the key callbacks without a prior mouse click
- [x] 8.3 Rebuild and confirm W/A/S/D and arrow keys move the object immediately after launch, while mouse gestures still work
