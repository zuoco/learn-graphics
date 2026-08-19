## Why

正在进行的 `add-mouse-interaction` 变更把手势拆成了两半：旋转/平移由 `ObjectController` 改模型矩阵，缩放由 `Camera` 改视图矩阵。但在单物体场景里，"转/移物体"和"转/移相机"在屏幕上是逐像素等价的，二者互为镜像。把四个手势统一为"视图操作"，全部通过 `Camera` 实现，可以去掉一个与 `Camera` 状态机高度重复的平行类，让"所有视图操作都通过相机"成为代码层面的唯一描述。

## What Changes

- **BREAKING**：Ctrl + 左键拖拽不再旋转物体，改为相机绕物体轨道旋转（相机位置绕目标点旋转，始终看向目标）。
- **BREAKING**：中键拖拽不再平移物体，改为相机在屏幕平面内平移。
- **BREAKING**：W/A/S/D 与方向键不再平移物体，改为相机在屏幕平面内平移；`ObjectController` 被删除，模型矩阵退回常量（物体固定在世界原点）。
- **BREAKING**：`Camera` 中原 FPS 式的 `onRMouseDown/onRMouseUp/onMouseMove/pitch/yaw/onKeyDown/onKeyUp` 被轨道旋转与屏幕平移实现取代，不再保留为死代码。
- 滚轮缩放保持现状：相机沿视线方向做带钳制的指数 dolly，中键平移期间忽略滚轮。
- `ui.slint` 保持严格的手势白名单转发，回调改名为相机语义（`mouse-rotate-*`、`mouse-pan-*`、`key-pan-*`），方向码映射不变。
- 屏幕上的可观察行为与已实现的 `add-mouse-interaction` 保持一致（方向感、1:1 平移、缩放钳制均不变），只是底层由"物体动"换成"相机动"。

## Capabilities

### New Capabilities
- `mouse-interaction`: 严格的视图导航输入——Ctrl + 左拖环绕、滚轮缩放、中键拖平移、W/A/S/D/方向键平移——全部实现为相机运动，物体变换保持恒定。

### Modified Capabilities

无。主规格目录 `openspec/specs/` 目前为空，本变更重新定义 `mouse-interaction` 能力（取代尚未归档的 `add-mouse-interaction` 中的同名能力）。

## Impact

- `main.cpp`：删除 `ObjectController` 实例与相关回调，所有输入回调改接 `Camera`；渲染时模型矩阵使用常量单位矩阵，视图矩阵仍是唯一动态量。
- `application/camera.h` / `application/camera.cpp`：新增轨道旋转（绕目标点、带四元数偏移）与屏幕平面平移能力，缩放沿用现有 dolly。
- `application/objectController.h` / `application/objectController.cpp`：删除。
- `ui.slint`：回调重命名（如 `key-object-pressed/released` → `key-pan-pressed/released`），事件转发逻辑不变。
- `math/quaternion.h`：保留，供 `Camera` 的轨道旋转使用。
- `openspec/changes/add-mouse-interaction`：被本变更取代；应用本变更前应先归档或丢弃该变更，避免两个变更定义同一能力。
