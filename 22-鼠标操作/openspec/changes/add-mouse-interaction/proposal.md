## Why

The demo currently spends its mouse and keyboard budget on camera navigation
(right-button orbit and W/A/S/D movement), while the rendered object itself cannot
be manipulated. This change moves the interaction model to the object: the keyboard
pans it, the wheel zooms the view, Ctrl + left drag rotates it, and middle-button
drag pans it one-to-one with the cursor. Every other mouse gesture is intentionally
ignored so the mapping stays unambiguous.

## What Changes

- **BREAKING**: plain right-button drag no longer orbits the camera, and W/A/S/D no
  longer move the camera. All mouse input outside the three gestures below is
  ignored.
- Add Ctrl + left-button drag to rotate the object around camera-space axes using a
  quaternion stored on the model side.
- Add mouse-wheel scrolling to zoom the camera along its view direction with an
  exponential, clamped dolly; wheel scrolling while the middle button is held is
  ignored.
- Add middle-button (wheel button) drag to pan the object in the camera-facing
  plane, tracking the cursor one-to-one.
- Repurpose W/A/S/D and add arrow keys (up/down/left/right) to pan the object in the
  screen plane continuously while held, using frame-rate-independent delta time.
- Extend `ui.slint` to forward Ctrl-aware left-button events, middle-button events,
  wheel events, and arrow-key input.

## Capabilities

### New Capabilities
- `mouse-interaction`: strict object-manipulation input — Ctrl + left-drag rotation,
  wheel zoom, middle-drag pan, and W/A/S/D/arrow-key pan — with every other mouse
  gesture ignored.

### Modified Capabilities

None. No existing spec capability is changed; the removal of camera orbit and camera
keyboard movement is captured here as a breaking change to current demo behavior.

## Impact

- `ui.slint`: replace camera event forwarding with strict left/middle/wheel/arrow-key
  routing and remove the right-button camera orbit callbacks.
- `main.cpp`: own an `ObjectController`, register the new callbacks, compute real
  frame time, and stop wiring keyboard and right-drag input to the camera.
- `application/camera.h` / `application/camera.cpp`: add zoom (dolly), camera basis
  vectors, fov, and per-pixel world scale; existing orbit/keyboard methods remain but
  are no longer wired.
- `application/objectController.h` / `application/objectController.cpp` (new): object
  position, quaternion rotation, drag/key state, and model-matrix composition.
- `math/quaternion.h` (new, included by `math/math.h`): quaternion type and
  quaternion-to-matrix conversion.
- Rendering: the model matrix becomes a dynamic translation-times-rotation transform
  applied through the existing shader pipeline.
