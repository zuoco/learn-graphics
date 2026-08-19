# 19-混合

---

## 为什么需要混合

深度测试只解决"谁挡住谁"。但真实场景还有**透明物体**（玻璃、粒子、半透明材质）：它们既不能被完全覆盖，也不能完全丢弃，而是需要把当前片元的颜色与颜色缓冲中已有的颜色**按比例合成**。

没有混合时，半透明三角形只能整体覆盖（或不画）——透过它看不到后面的东西，透明等于不存在。

## 原理：Alpha 混合公式

混合发生在片段着色之后，把**片元颜色（src）**与**颜色缓冲中该像素的已有颜色（dst）**合成，写回同一位置（读-改-写）：

```
result = src * α + dst * (1 - α)      α = src.mA / 255
```

- 四个通道（R/G/B/A）全部按同一公式混合；
- 公式**硬编码**在 `GPU::blend()`，等价于 OpenGL 的 `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`——本课没有 `blendFunc()/blendEquation()` 接口，没有预乘 Alpha，没有逐通道因子；
- 边界情况自洽：α = 1 时 result = src（完全覆盖），α = 0 时 result = dst（等于没画）。

## 状态接口（GPU）

```cpp
sgl->enable(BLENDING);   // 开启混合（demo 在 prepare() 中显式调用）
sgl->disable(BLENDING);  // 关闭
```

| 状态 | 常量（`global/base.h`） | 成员 | 默认 |
|---|---|---|---|
| 面剔除（17 课） | `CULL_FACE = 1` | `mEnableCullFace` | 开启 |
| 深度测试（18 课） | `DEPTH_TEST = 2` | `mEnableDepthTest` | 开启 |
| 混合（本课） | `BLENDING = 3` | `mEnableBlending` | **关闭** |

> 与前两个状态不同，混合**默认关闭**，必须显式 `enable(BLENDING)` 才生效。

## 实现

管线末尾的片段循环（`gpu/gpu.cpp`）——混合接在深度测试**之后**、写颜色缓冲**之前**：

```cpp
for (uint32_t i = 0; i < rasterOutputs.size(); ++i) {
    mShader->fragmentShader(rasterOutputs[i], fsOutput);       // 填 mPixelPos / mDepth / mColor
    pixelPos = fsOutput.mPixelPos.y * mFrameBuffer->mWidth + fsOutput.mPixelPos.x;

    if (mEnableDepthTest && !depthTest(fsOutput)) continue;    // 深度不过 → 丢弃，不混合

    RGBA color = fsOutput.mColor;
    if (mEnableBlending) { color = blend(fsOutput); }          // 本课新增

    mFrameBuffer->mColorBuffer[pixelPos] = color;
}
```

```cpp
RGBA GPU::blend(const FsOutput& output) {
    RGBA result;
    uint32_t pixelPos = output.mPixelPos.y * mFrameBuffer->mWidth + output.mPixelPos.x;
    RGBA dst = mFrameBuffer->mColorBuffer[pixelPos];   // 读：颜色缓冲里的旧颜色
    RGBA src = output.mColor;                          // 新：当前片元颜色

    float weight = static_cast<float>(src.mA) / 255.0f;

    result.mR = src.mR * weight + dst.mR * (1.0f - weight);
    result.mG = src.mG * weight + dst.mG * (1.0f - weight);
    result.mB = src.mB * weight + dst.mB * (1.0f - weight);
    result.mA = src.mA * weight + dst.mA * (1.0f - weight);   // Alpha 也混合
    return result;
}
```

要点：

- **先深度、后混合**：深度测试不过的片段直接丢弃，不会参与混合——被不透明物体挡住的透明片段完全不可见；
- 由此产生**绘制顺序要求**：透明物体必须手动按**远→近**排序绘制。顺序反了，近处的透明片段先写，远处的后画时被深度测试丢弃，混合失效。本课没有透明排序机制，顺序由调用方保证；
- 混合结果**包含 Alpha 的混合**：颜色缓冲的 alpha 从 `clear()` 重置的 0 开始逐层累积；
- 混合**不修改深度缓冲**：透明片段照常通过深度测试并更新深度（demo 里蓝/彩色三角形都比先画的黄色更近，所以能正常混合而非被丢弃）。

## 观察效果

窗口显示三个互相重叠的三角形（画面静止，`transform()` 里动画已注释）：

- 不透明**黄色**（α = 1.0，z = -0.8）——最远，**先画**；
- 半透明**蓝色**（α = 0.5，z = -0.5）——中间；
- 半透明**彩色**三角形（红/绿/蓝顶点，α = 0.3，z = 0）——最近，**最后画**。

正确的输出：重叠区呈现逐层混合——蓝色混到黄色上、彩色混到蓝色上。

修改 `main.cpp` 可对比验证：

- 注释掉 `prepare()` 里的 `sgl->enable(BLENDING)`：重叠区变成**后画者的纯色**，"透过"效果消失；
- 把彩色三角形的 alpha 从 0.3 改成 1.0：它退化为不透明，混合公式自动变成完全覆盖；
- 把三个三角形的绘制顺序**反过来**（近的先画）：后画的蓝/黄在重叠区全被深度测试丢弃，只剩最近的彩色三角形——这正是"透明物体必须远→近排序"的原因。

## 与上一课的关系

| | 深度测试（18 课） | 混合（本课） |
|---|---|---|
| 回答的问题 | 谁可见？ | 可见片段之间颜色如何合成？ |
| 粒度 | 每个片段 | 每个片段 |
| 结果 | 丢弃 or 写入 | 覆盖 or 按 α 合成 |

两者在管线中相邻：深度测试决定片段**能不能写**，混合决定能写的片段**写成什么颜色**。没有深度测试，透明物体失去"远近"概念；没有混合，透明物体只能整体覆盖。先深度、后混合，透明排序由绘制顺序手动保证——是本课 demo 成立的前提。

构建运行：`./build.sh`（可执行目标 `softRenderer_19`）。
