# 18-深度测试

---

## 为什么需要深度测试

光栅化**没有自动遮挡**, 这个导致后画的片段直接覆盖先画的，与远近无关。  
演示场景里两个三角形有重叠区域：

- 先画**近处**的彩色三角形（z = 0）
- 再画**远处**的黄色三角形（z = -0.3）

没有深度测试时，黄色三角形后画，会把重叠区整个覆盖，远处的物体盖住了近处的物体，完全违反直觉。  
真实场景动辄成千上万个三角形，绘制顺序无法手工保证，所以需要一个 `"逐像素判断谁更近"` 的机制，这就是 Z-Buffer 深度缓冲。


## 原理：深度缓冲（Z-Buffer）

新增一块与颜色缓冲同尺寸的**深度缓冲**（`FrameBuffer::mDepthBuffer`，每像素一个 `float`），记录该像素当前已绘制片段的最小深度：

1. 清屏时整个深度缓冲重置为 `1.0f`（最远，见下）；
2. 每个片段在片段着色器之后、写颜色之前，先与深度缓冲中该像素的旧深度比较；
3. **更近 → 通过**：写入颜色缓冲，并**用新深度更新**深度缓冲；
4. **更远 → 丢弃**：不写颜色，缓冲保持不变。


本课的深度值取**屏幕空间 z**：NDC z（近 -1 → 远 +1）经 `screenMatrix` 映射到 `[0, 1]`（近 0 → 远 1），深度缓冲初始值 `1.0f` 恰好对应"无限远"。

## 状态接口（`GPU`）

与 OpenGL 风格一致的两个接口：

```cpp
sgl->enable(DEPTH_TEST);       // 开启深度测试
sgl->depthFunc(DEPTH_LESS);    // 深度函数：更近才通过（默认值）
```

| 接口 | 取值（`global/base.h`） | 对应成员 |
|---|---|---|
| `enable(DEPTH_TEST)` / `disable(DEPTH_TEST)` | `DEPTH_TEST = 2` | `mEnableDepthTest` |
| `depthFunc()` | `DEPTH_LESS = 0` / `DEPTH_GREATER = 1` | `mDepthFunc` |

> 只实现了两种深度函数（无 EQUAL / LEQUAL 等）。**`mEnableDepthTest{ true }` 默认开启**（与 OpenGL 默认关闭不同，同面剔除的设定）；demo 未显式调用 `depthFunc()`，用的是默认 `DEPTH_LESS`。

## 实现

`gpu/gpu.cpp` 管线末尾的片段循环：

```cpp
FsOutput fsOutput;                                     // 声明在循环外复用
for (auto& vsOut : rasterOutputs) {
    mShader->fragmentShader(vsOut, fsOutput);          // 填 mPixelPos / mDepth / mColor
    if (mEnableDepthTest && !depthTest(fsOutput)) continue;  // 深度测试失败 → 丢弃
    mFrameBuffer->mColorBuffer[pixelPos] = fsOutput.mColor;  // 通过 → 写颜色
}
```

```cpp
bool GPU::depthTest(const FsOutput& output) {
    uint32_t pixelPos = output.mPixelPos.y * mFrameBuffer->mWidth + output.mPixelPos.x;
    float oldDepth = mFrameBuffer->mDepthBuffer[pixelPos];
    switch (mDepthFunc) {
    case DEPTH_LESS:                       // 更近（更小）才通过
        if (output.mDepth < oldDepth) {
            mFrameBuffer->mDepthBuffer[pixelPos] = output.mDepth;  // 通过才更新深度
            return true;
        }
        return false;
    case DEPTH_GREATER:                    // 更远（更大）才通过
        if (output.mDepth > oldDepth) {
            mFrameBuffer->mDepthBuffer[pixelPos] = output.mDepth;
            return true;
        }
        return false;
    default:
        return false;
    }
}
```

要点：

- **深度缓冲只在测试通过时更新**（返回 `true` 的分支内），与 OpenGL 一致；
- 片段着色器**先于**深度测试执行——即使被丢弃也算了颜色。硬件/高性能实现会先做深度测试再着色（Early-Z），本课为讲解清晰没做；
- `GPU::clear()` 每帧同时重置颜色与深度（深度回 `1.0f`）——不调用 clear，深度会跨帧累积，旧三角形的深度残留会挡住新三角形；
- `FsOutput fsOutput` 声明在循环外复用，`fragmentShader` 每次全量填充 `mPixelPos` / `mDepth` / `mColor` 所以没有残留问题；
- ⚠️ **`DEPTH_GREATER` 的坑**：`trim()` 把 NDC z 限制在 `[-1, 1]`，屏幕 z 恒 ≤ 1.0，而深度缓冲初始 `1.0f`——`DEPTH_GREATER` 下任何片段都不可能严格大于旧深度，**画面全黑**。想验证此函数需先改小缓冲初始值。

## 观察效果

运行后窗口显示两个重叠三角形（画面静止，`transform()` 里的旋转/相机动画已注释）。正确的输出是：**重叠区显示近处的彩色三角形**（红/绿/蓝），远处后画的黄色只在自己独有区域出现。

修改 `main.cpp` 可对比验证：

- `sgl->disable(DEPTH_TEST)`：重叠区变成黄色——深度测试失效，"后画的赢"；
- 把两个三角形的 z 互换（positions0 改为 z=-0.3、positions1 改为 z=0）：重叠区应显示黄色；
- `sgl->depthFunc(DEPTH_GREATER)`：整个画面消失（上面那个坑）。

## 与上一课的关系

| | 面剔除（17 课） | 深度测试（本课） |
|---|---|---|
| 时机 | 光栅化**前** | 光栅化**后** |
| 粒度 | 整个三角形 | 每个片段 |
| 作用 | 省计算量（背面不画） | 保证正确性（近处胜出） |

两者一粗一细，配合使用：面剔除把看不见的三角形提前扔掉，深度测试保证剩下三角形的逐像素遮挡正确。

构建运行：`./build.sh`（可执行目标 `softRenderer_18`）。
