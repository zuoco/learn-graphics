## 1. Camera 状态机改造

- [x] 1.1 把方向码枚举与位掩码从 `objectController.h` 迁入 `camera.h`，改名为 `PanDirection`（0=上 1=下 2=左 3=右）与 `PAN_MOVE_UP/DOWN/LEFT/RIGHT`
- [x] 1.2 删除旧 FPS 成员与方法：`mYaw/mPitch/mSpeed/mMoveState/mMouseMoving`、`onRMouseDown/onRMouseUp`、`onKeyDown(uint32_t)/onKeyUp(uint32_t)`、`pitch()/yaw()`、`MOVE_*` 宏
- [x] 1.3 新增状态与接口声明：`mRotateMoving/mPanMoving/mKeyState/mKeySpeed/mOrbitRotation/mOrbitTarget/mCurrentMouseX/mCurrentMouseY`，`onOrbitDown/onOrbitUp/onPanDown/onPanUp/onMouseMove(x,y,viewportHeight)/onKeyDown(int)/onKeyUp(int)/update(float dt)/isPanActive()/getOrbitTarget()`
- [x] 1.4 实现环绕：沿用 `qYaw/qPitch` 左乘合成 `mOrbitRotation`，`R⁻¹` 作用于相机偏移；`|offset| ≤ ε` 时改为原地旋转 `mFront`
- [x] 1.5 实现平移：中键拖用 `mPosition -= right*dx*scale + up*dy*scale`（scale 含 `OBJECT_REFERENCE_DEPTH=1` 深度换算），键盘平移用 `mPosition -= direction*speed*dt`
- [x] 1.6 实现 `update(dt)`：结算键盘位移并用 `lookAt(mPosition, mPosition + mFront, mTop)` 重建视图矩阵；`onWheelScroll` 保持不变

## 2. main.cpp 接线

- [x] 2.1 删除 `ObjectController` 的声明/构造/析构、`OBJECT_REFERENCE_DEPTH` 常量与每帧 depth/scale 计算
- [x] 2.2 `prepare()` 中把 `shader->mModelMatrix` 设为常量单位矩阵，`render()` 不再写模型矩阵
- [x] 2.3 环绕/平移/移动/滚轮/键盘回调全部改接 `Camera`，`mouse-moved` 调 `camera->onMouseMove(x, y, HEIGHT)`，定时器调 `camera->update(dt)`
- [x] 2.4 保留启动时的 `set_focus_item(...)` 初始焦点调用

## 3. ui.slint 转发层

- [x] 3.1 回调改名：`key-object-pressed/released` → `key-pan-pressed/released`，`mouse-rotate-pressed/released` → `mouse-orbit-pressed/released`
- [x] 3.2 确认 `pointer-event` 白名单、`scroll-event`、`key-direction` 方向码映射逻辑不变

## 4. 删除与构建

- [x] 4.1 删除 `application/objectController.h` 与 `application/objectController.cpp`
- [x] 4.2 用全新 build 目录重新 configure + build（显式传 `Slint_DIR`）
- [x] 4.3 确认 `math/quaternion.h` 仍被 `Camera` 使用，无对 `ObjectController` 的残留引用

## 5. 验证

- [ ] 5.1 Ctrl+左拖环绕方向正确、松键停止；普通左拖与右键拖无任何响应
- [ ] 5.2 中键拖 1:1 跟手、松键停止；中键按住期间滚轮不缩放
- [ ] 5.3 滚轮缩放方向正确且距离钳制在 [0.2, 20]
- [ ] 5.4 W/A/S/D 与四个方向键连续平移、组合方向不加速、重复按键不叠加、无需先点击即可响应
- [ ] 5.5 白名单外输入无响应，任意手势下物体模型矩阵保持恒定（画面行为与改造前逐像素一致）
- [x] 5.6 `openspec validate move-interactions-to-camera --strict --no-interactive` 通过

## 6. 变更收尾

- [ ] 6.1 应用本变更前归档或丢弃 `add-mouse-interaction`，避免两个变更定义同一 `mouse-interaction` 能力
