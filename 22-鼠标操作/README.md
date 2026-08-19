# Soft Renderer 图形课程 · 第 22 课 鼠标操作

本课的核心是 **Camera 与视图交互**：把场景浏览统一实现为相机运动，物体固定在世界原点，视图矩阵成为唯一的动态变换。界面层（Qt6 QML）和软件渲染管线只负责显示与转发输入，不是本课重点。

视图变化本质就是相机运动, 而相机变换最终都是调用 update 来实现, 而update最终就是更新视图矩阵.   

## Camera 的设计

`application/camera.h` / `application/camera.cpp` 是全部核心逻辑所在。相机持有：

- **`mPosition` / `mFront`**：位置与视线方向，初始朝 -Z。
- **`getRight()` / `getUp()`**：由视线与上参考向量叉乘得到的正交基向量，是旋转、平移、缩放的方向基准。
- **`mOrbitTarget`**：环绕与缩放的目标点，即物体世界原点。
- **`mOrbitRotation`**：相对目标点的四元数轨道旋转。
- **`mViewMatrix` / `mProjectionMatrix`**：投影矩阵只在构造时计算一次，视图矩阵每帧用 `lookAt` 重建后交给着色器。

## 视图交互手势

四种手势全部收敛到 `Camera` 的输入方法：

| 操作 | 相机行为 | 实现 |
| --- | --- | --- |
| Ctrl + 左键拖拽 | 绕目标点轨道旋转，视线始终指向目标 | `onOrbitDown` / `onOrbitUp` / `onMouseMove` |
| 滚轮 | 沿视线方向的指数 dolly 缩放，带最近 0.2、最远 20 的距离钳制 | `onWheelScroll` |
| 中键拖拽 | 在屏幕平面内平移，画面与光标 1:1 同向 | `onPanDown` / `onPanUp` / `onMouseMove` |
| W/A/S/D、方向键 | 按住时以 `dt` 结算的持续平移，可多键组合 | `onKeyDown` / `onKeyUp` / `update` |

`onMouseMove` 中环绕优先于平移；中键平移期间滚轮缩放被屏蔽，保证手势互不冲突。

## 关键技术点

- **四元数轨道旋转**：每次拖拽把 yaw/pitch 增量合成为小四元数，再乘入 `mOrbitRotation`；应用时把共轭旋转 R⁻¹ 作用到相机相对目标的偏移上（用转置矩阵实现求逆），避免万向锁。相机与目标重合时退化为"原地转头"。
- **屏幕平面 1:1 平移**：`worldUnitsPerPixel(depth, viewportHeight)` 依据垂直视场角与深度把像素位移换算为世界位移，使画面内容与光标严格同步。
- **帧率无关的键盘平移**：按键用位掩码记录状态，`update(dt)` 每帧按真实时间步长结算，速度与帧率无关。
- **指数缩放**：距离乘 `0.85^(deltaY/60)`，每格滚轮缩放比为 0.85，再钳制到有效区间。

## 输入如何到达相机

QML 只做方向码映射和白名单转发，经 `RendererBridge` 原样调用 `Camera` 的上述输入方法；桥接代码不包含任何相机逻辑。

## 构建与运行

需要 C++17、CMake 3.16+ 与 Qt6（Quick）：

```bash
./build.sh        # 配置、编译并运行（Debug）
./build.sh -b     # 仅编译不运行
./build.sh -r     # Release 构建并运行
```

运行后即可用下表的手势验证相机交互。
