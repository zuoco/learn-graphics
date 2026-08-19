# 17-面剔除

本章为渲染管线新增 **面剔除（Face Culling）** 阶段：渲染前判断三角形是"正面"还是"背面"朝向相机，把背面三角形直接丢弃，不画。

> 项目总览、完整章节列表、依赖安装请参见 [顶层 README](../README.md)。

---

## 面剔除是什么

3D 物体（立方体、球等）是**封闭**的。站在外面看，你永远只能看到物体的外表面：

- 面向相机的面 → 可见，要画
- 背向相机的面 → 被物体自己挡住，画了也看不见，纯浪费计算量

一个典型场景里约**一半**的三角形是背面。剔除掉它们，光栅化和片段着色的工作量直接减半——这是 3D 渲染中成本最低、收益最大的优化之一（OpenGL 里只需 `glEnable(GL_CULL_FACE)` 一行）。

```
        ◀── 相机在看这里
        │
   ┌────┴────┐
   │  A(正面) │   ← 面向相机，画
   └─────────┘
   ┌─────────┐
   │  B(背面) │   ← 背向相机，被 A 挡住，剔除不画
   └─────────┘
```

> 注意：只有封闭物体才能剔除。双面可见的物体（纸片、透明玻璃、水面、从内部观察）不能开剔除，否则面会莫名消失。

---

## 原理：绕序判定正反面

三角形三个顶点的连接顺序（**绕序，Winding Order**）决定了法向量的方向。**从正面看是逆时针（CCW），从背面看就变成顺时针（CW）**——绕序随观察角度反转：

```
   正面（CCW）          背面（CW，绕序翻转）
   v0 ──────── v1      v0 ──────── v1
    \         /         \         /
     \   ▲   /           \   ▼   /
      \     /             \     /
       v2                  v2
```

约定"哪种绕序是正面"后，用叉积 `normal = cross(v1 - v0, v2 - v0)` 求法向量，比较 z 分量符号即可判定。NDC 空间为右手系、z 正方向朝向屏幕外：

| 正面绕序（`frontFace()`） | 正面判定 | 背面判定 |
|---|---|---|
| `FRONT_FACE_CCW`（逆时针） | `normal.z > 0` | `normal.z < 0` |
| `FRONT_FACE_CW`（顺时针） | `normal.z < 0` | `normal.z > 0` |

面剔除必须放在透视除法**之后**（NDC 空间法向量 z 符号才有意义）、屏幕映射**之前**（屏幕空间无法判断正背面）。

---

## 状态接口（`GPU`）

与 OpenGL 风格一致的三个状态接口：

```cpp
sgl->enable(CULL_FACE);              // 开启面剔除
sgl->frontFace(FRONT_FACE_CCW);      // 约定逆时针为正面
sgl->cullFace(BACK_FACE);            // 剔除背面（也可剔除正面）
```

| 接口 | 取值（`global/base.h`） | 对应成员 |
|---|---|---|
| `enable(CULL_FACE)` / `disable(CULL_FACE)` | `CULL_FACE = 1` | `mEnableCullFace` |
| `frontFace()` | `FRONT_FACE_CW = 0` / `FRONT_FACE_CCW = 1` | `mFrontFace` |
| `cullFace()` | `FRONT_FACE = 0` / `BACK_FACE = 1` | `mCullFace` |

> 注意：`frontFace()` 取的是绕序枚举，`cullFace()` 取的是"剔除哪一面"的枚举，两者维度不同。在 `GPU::drawElement()` 中仅 `DRAW_TRIANGLES` 且开启 `CULL_FACE` 时，逐三角形调用 `Clipper::cullFace()` 执行剔除。

---

## 实现（`Clipper::cullFace`）

`gpu/clipper.cpp`，输入 NDC 空间三个顶点，返回该三角形是否**保留**：

```cpp
bool Clipper::cullFace(const uint32_t& frontFace, const uint32_t& cullFace,
                       const VsOutput& v0, const VsOutput& v1, const VsOutput& v2) {
    math::vec3f edge1 = v1.mPosition - v0.mPosition;
    math::vec3f edge2 = v2.mPosition - v0.mPosition;
    math::vec3f normal = math::cross(edge1, edge2);

    if (cullFace == BACK_FACE) {                  // 剔除背面
        if (frontFace == FRONT_FACE_CCW)
            return normal.z > 0;                  // 逆时针为正面 → normal.z > 0 是正面，保留
        else
            return normal.z < 0;                  // 顺时针为正面 → normal.z < 0 是正面，保留
    } else {                                      // 剔除正面（语义相反）
        if (frontFace == FRONT_FACE_CCW)
            return normal.z < 0;
        else
            return normal.z > 0;
    }
}
```

⚠️ **返回语义**：`cullFace()` 返回 `true` 表示**保留**该三角形（不被剔除），与函数名的字面含义相反；`GPU::drawElement()` 中仅 `true` 才写入后续阶段。

---

## 观察效果

`main.cpp` 的 `prepare()` 中 `enable(CULL_FACE); frontFace(FRONT_FACE_CCW); cullFace(BACK_FACE);`，演示一个绕 Y 轴旋转的彩色三角形（indices `{0, 1, 2}`，CCW）：

- 面朝相机时可见，旋转 180° 变成背面时被剔除消失；
- `sgl->disable(CULL_FACE)` 关掉剔除，三角形全程可见；
- `frontFace(FRONT_FACE_CW)` 交换绕序约定，三角形将全程被剔除；
- `cullFace(FRONT_FACE)` 改为剔除正面，效果与默认相反。

> 若建模时三角形绕序不统一（有的 CCW 有的 CW），开启剔除后会出现"部分面莫名消失"——这是 3D 开发中的经典 bug。

构建运行：`./build_and_run.sh`（可执行目标 `softRenderer_17`）。
