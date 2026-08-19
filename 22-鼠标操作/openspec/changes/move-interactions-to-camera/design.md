## Context

单物体场景：三角形局部顶点位于 z=-1，物体世界原点 (0,0,0) 与相机初始位置重合；软件渲染器把世界 +Y 画在屏幕下方，Slint 鼠标 y 向下增长。`add-mouse-interaction` 已实现物体侧手势（`ObjectController` 改模型矩阵），相机侧只有滚轮缩放；`Camera` 中旧 FPS 方法是未接线的死代码。`application/CMakeLists.txt` 用 `GLOB_RECURSE` 收集 cpp。动机见 proposal.md。

## Goals / Non-Goals

**Goals:**

- 屏幕可观察行为与 `add-mouse-interaction` 已实现版本逐像素一致：方向感、1:1 平移、缩放钳制都不变。
- `Camera` 成为所有视图操作的唯一实现者；物体模型矩阵恒定；`ObjectController` 消失。
- `ui.slint` 继续做薄转发；`math/quaternion.h` 保留并用于相机轨道旋转。

**Non-Goals:**

- 不改渲染管线/着色器；不加多物体、光照、FOV 缩放或物体缩放。
- 不保留旧 FPS 视角方法（明确删除，不留死代码）。

## Decisions

### 1. 物体世界原点作为固定的环绕/缩放目标

`Camera` 新增 `mOrbitTarget`，默认 `(0,0,0)`（物体世界原点，与现 `ObjectController` 起点一致）。平移不移动目标；环绕与缩放都围绕该点。初始相机与目标重合是现状的一部分（相机与物体原点都在原点）。

备选：用三角形视觉中心 `(0, 0.25, -1)` 作目标——否决：会改变初始 pitch，破坏像素级一致。

### 2. 环绕 = 物体侧四元数增量的共轭作用于相机位姿

拖拽增量沿用 `ObjectController` 已验证的合成方式：

`qYaw = quatFromAxisAngle(cameraUp, -dx * s)`、`qPitch = quatFromAxisAngle(cameraRight, dy * s)`，`R = normalize(qYaw * qPitch * R)`（s = DEG2RAD(0.05)，2026-08-14 由 0.1 调低，属可调常量）。

相机位姿应用 `R⁻¹`：

- 若 `offset = mPosition - mOrbitTarget` 长度 > ε：`mPosition = mOrbitTarget + R⁻¹·offset`（四元数向量旋转），随后 `mFront = normalize(mOrbitTarget - mPosition)`。
- 若长度 ≤ ε（初始重合）：offset 恒为零，位置不动，改为 `mFront = R⁻¹·mFront`（原地转头）。

一致性依据：`V' = V·R`——"相机转 R⁻¹"与"物体转 R"渲染出同一幅画面，因此 R 的符号沿用现状即可保证屏幕方向不变。两个分支使用同一条 `R⁻¹` 规则，距离越过 ε 时行为连续。

备选：yaw/pitch 球面角轨道——否决：初始距离为零时同样退化，且重新引入万向节与俯仰钳制问题。

### 3. 平移 = 物体侧平移的取反，作用于相机

- 中键拖：`mPosition -= cameraRight * dx * scale + cameraUp * dy * scale`，其中 `scale = worldUnitsPerPixel(dot(T - mPosition, mFront) + OBJECT_REFERENCE_DEPTH, viewportHeight)`。`OBJECT_REFERENCE_DEPTH = 1.0` 移入 camera.cpp。
- 键盘：方向位掩码合成方向向量（上 = -cameraUp，下 = +cameraUp，左 = -cameraRight，右 = +cameraRight，与现物体侧一致），然后 `mPosition -= direction * keySpeed * dt`（keySpeed = 0.6，dt 帧率无关）。
- 目标点 T 固定不随平移移动：物体固定在世界原点，"平移物体"与"反向平移相机"等价。

备选：平移时同步移动 T——否决：T 是固定世界点，移动它会让后续环绕与缩放失去参考。

### 4. Camera 状态机取代旧 FPS 状态

- 保留：`mPosition/mFront/mTop/mViewMatrix/mProjectionMatrix/mFovY/mSensitivity/mCurrentMouseX/mCurrentMouseY`。
- 删除：`mYaw/mPitch/mSpeed/mMoveState/mMouseMoving`、`onRMouseDown/onRMouseUp`、`onKeyDown(uint32_t)/onKeyUp(uint32_t)`、`pitch()/yaw()`、`MOVE_*` 宏。
- 新增：`mRotateMoving/mPanMoving/mKeyState/mKeySpeed/mOrbitRotation(quat)/mOrbitTarget`；`onOrbitDown(x,y)/onOrbitUp()/onPanDown(x,y)/onPanUp()/onMouseMove(x,y,viewportHeight)/onKeyDown(int)/onKeyUp(int)/update(float dt)/isPanActive()/getOrbitTarget()`。
- 方向码枚举与位掩码（0=上 1=下 2=左 3=右）从 objectController.h 迁入 camera.h，改名为 `PanDirection` / `PAN_MOVE_*`。
- `update(dt)` 结算键盘平移，并用 `lookAt(mPosition, mPosition + mFront, mTop)` 重建视图矩阵。

### 5. 缩放保持现状

`onWheelScroll(deltaY, target)` 的指数 dolly 与 [0.2, 20] 钳制不变；main 传 `getOrbitTarget()`；`isPanActive()` 为真时 main 跳过调用。初始 distance=0 时钳到 0.2，与现状一致。

### 6. main.cpp 收缩

- 删除 `ObjectController` 全局与 `OBJECT_REFERENCE_DEPTH`；`render()` 的模型矩阵改为 prepare 时设置一次的常量单位矩阵。
- 环绕/平移/键盘回调全部改接 `Camera`；`mouse-moved` 直接调 `camera->onMouseMove(x, y, HEIGHT)`；定时器调 `camera->update(dt)`。
- 初始焦点 `set_focus_item(...)` 保留不变。

### 7. ui.slint 只改名不改逻辑

- `key-object-pressed/released` → `key-pan-pressed/released`；`mouse-rotate-pressed/released` → `mouse-orbit-pressed/released`。
- `pointer-event` 的白名单判断、`scroll-event`、`key-direction` 映射（w/W/s/S/a/A/d/D + 四方向键 → 0-3）全部不变。

### 8. 删除 ObjectController

- 删除 `application/objectController.h/.cpp`；`GLOB_RECURSE` 需要重新 configure 才会把文件移出编译列表。
- `math/quaternion.h` 保留（`Camera` 轨道旋转使用）。

## Risks / Trade-offs

- 初始相机与目标重合导致环绕退化 → 距离 ≤ ε 时走原地转头分支，距离 > 0 后自动切换轨道环绕；两分支共用 `R⁻¹` 规则保证连续性。
- 符号镜像错误（拖右/拖上/W 的方向感反向）→ 依据 `V' = V·R` 与平移取反对映映射逐手势人工验证；本渲染器 +Y 朝下是最易错点。
- 首次滚轮在 distance=0 时跳到最小距离 0.2 → 与现有行为一致，属既有行为而非回归。
- 删除 FPS 方法后失去课程参考材料 → 用户已确认删除；如需保留可先挪进课程笔记而非代码。
- 回调改名触发 Slint 重新生成代码；旧 build 目录可能残留 objectController 目标文件 → 使用全新 build 目录配置。
- macOS 上 Command 被识别为 control → 与现状一致，只影响快捷键习惯，不影响正确性。

## Migration Plan

纯本地演示，无数据或外部系统；回滚即还原被删文件。应用本变更前需归档或丢弃 `add-mouse-interaction`（两个变更定义同一能力会冲突）。验证方式：全新 build 目录 configure + build，逐手势人工核对屏幕方向、1:1 平移、缩放钳制与白名单外输入无响应。

## Open Questions

无阻塞项。灵敏度、键盘速度、缩放比率均为可调常量，不改变规格。
