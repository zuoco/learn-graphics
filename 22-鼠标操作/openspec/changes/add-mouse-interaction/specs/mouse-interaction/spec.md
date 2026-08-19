## Purpose

Enables direct manipulation of the rendered object — rotation, zoom, and panning —
through a strict allowlist of mouse gestures plus keyboard panning, replacing the
previous camera-centric mouse and keyboard controls.

## ADDED Requirements

### Requirement: Ctrl + left-button drag rotates the object

The system SHALL rotate the object around camera-space axes while the user holds
Ctrl and drags with the left button. A horizontal drag SHALL rotate the object
around the camera's up axis and a vertical drag SHALL rotate it around the camera's
right axis so the object's visible top edge follows the drag direction. The rotation
SHALL be proportional to the drag delta and SHALL NOT change the camera's position
or orientation. A left-button drag without Ctrl SHALL have no effect, and a
right-button drag SHALL have no effect.

#### Scenario: Rotating with Ctrl and left drag
- **WHEN** the user holds Ctrl, presses the left button, and drags 30 pixels horizontally
- **THEN** the object's rotation changes around the camera's up axis proportionally to the drag
- **AND** the camera view matrix does not change

#### Scenario: Vertical drag rotates around the camera right axis
- **WHEN** the user holds Ctrl, presses the left button, and drags upward
- **THEN** the object rotates around the camera's right axis so its visible top edge moves upward on screen
- **AND** the camera view matrix does not change

#### Scenario: Plain left drag has no effect
- **WHEN** the user drags with the left button without holding Ctrl
- **THEN** neither the object rotation nor the camera view changes

#### Scenario: Right-button drag has no effect
- **WHEN** the user drags with the right button
- **THEN** neither the object rotation nor the camera view changes

#### Scenario: Rotation stops on release
- **WHEN** the user releases the left button after a Ctrl + drag
- **THEN** subsequent mouse movement no longer rotates the object

### Requirement: Mouse-wheel scroll zooms the camera

The system SHALL zoom the camera in and out along its current view direction when
the user scrolls the mouse wheel. Scrolling the wheel away from the user SHALL zoom
in and scrolling it toward the user SHALL zoom out. The zoom SHALL be clamped to
configured minimum and maximum distances and SHALL NOT alter the object transform or
the camera orientation. Wheel scrolling SHALL be ignored while the middle button is
held.

#### Scenario: Wheel up zooms in
- **WHEN** the user scrolls the wheel up by one notch
- **THEN** the camera moves closer to the object along the view direction
- **AND** the object transform and camera orientation do not change

#### Scenario: Wheel down zooms out
- **WHEN** the user scrolls the wheel down by one notch
- **THEN** the camera moves farther from the object along the view direction
- **AND** the object transform and camera orientation do not change

#### Scenario: Zoom distance is clamped
- **WHEN** the user keeps scrolling in one direction past the configured limit
- **THEN** the camera distance stops changing at the limit
- **AND** no other scene state changes

#### Scenario: Wheel scrolling is ignored during middle-button pan
- **WHEN** the user holds the middle button and scrolls the wheel
- **THEN** the camera distance does not change
- **AND** the object keeps panning according to the drag

### Requirement: Middle-button drag pans the object with the cursor

The system SHALL translate the object in the camera-facing plane while the user
holds the middle (wheel) button and drags. Dragging right SHALL move the object to
the viewer's right, dragging up SHALL move it upward in the view, and the translation
SHALL track the cursor one-to-one. The camera SHALL remain unchanged. Releasing the
middle button SHALL stop the movement.

#### Scenario: Middle drag follows the cursor
- **WHEN** the user presses the middle button and drags 20 pixels right and 10 pixels up
- **THEN** the object moves right and up in the view by amounts that match the cursor movement
- **AND** the camera view and projection matrices do not change

#### Scenario: Pan stops on release
- **WHEN** the user releases the middle button
- **THEN** subsequent mouse movement no longer moves the object

### Requirement: W/A/S/D and arrow keys pan the object

The system SHALL translate the object in the camera-facing screen plane while W,
A, S, D, or the arrow keys are held. W and up arrow SHALL move the object up, S and
down arrow SHALL move it down, A and left arrow SHALL move it left, and D and right
arrow SHALL move it right. The movement SHALL continue while a key is held, SHALL
combine multiple directions without increasing the speed, and SHALL NOT change the
camera. Key-repeat events SHALL NOT add extra movement.

#### Scenario: Holding W moves the object up
- **WHEN** the user holds W
- **THEN** the object moves upward on screen continuously
- **AND** the camera position and orientation do not change

#### Scenario: An arrow key maps to the same direction
- **WHEN** the user holds the up arrow key
- **THEN** the object moves upward exactly as it does for W

#### Scenario: Releasing the key stops the movement
- **WHEN** the user releases S after holding it
- **THEN** the object stops moving down

#### Scenario: Keys respond without a prior mouse click
- **WHEN** the user launches the app and presses W or an arrow key before clicking anywhere
- **THEN** the object moves in the expected screen direction
- **AND** the camera position and orientation do not change

### Requirement: Input is a strict allowlist

Only the gestures listed in this capability SHALL produce a response. Any other
mouse input SHALL be ignored, and the camera SHALL NOT respond to keyboard keys or
right-button drags.

#### Scenario: Unlisted mouse input is ignored
- **WHEN** the user left-clicks without Ctrl or right-clicks and drags
- **THEN** no object or camera state changes

#### Scenario: The camera has no keyboard control
- **WHEN** the user presses W
- **THEN** the camera position and orientation stay unchanged while the object pans
