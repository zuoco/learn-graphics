# 23-光照：CPU 软件渲染器中的基础光照

> 本课程在纯 CPU 软件渲染器（C++17 + Qt 6 Quick/QML）中实现基于纹理的基础光照，最终渲染出一个被平行光照射的立方体。   
> 光照计算核心代码: lightShader.    

## 核心要点

- **光照模型**：环境光（ambient）+ 漫反射（diffuse），无镜面高光。
  - 漫反射系数：`diff = clamp(dot(normal, -lightDir), 0, 1)`
  - 片元颜色：`texColor * diff * lightColor + texColor * envLight`
- **光源类型**：平行光（`DirectionalLight`），包含 `color` 与 `direction` 两个 uniform；环境光用常量 `envLight` 近似全局间接光。
- **着色器扩展**：新增 `LightShader`，顶点着色器输出位置、法线与 UV，片元着色器采样纹理作为反照率（albedo）再乘以光照结果。
- **顶点数据**：立方体顶点改为“位置 + 法线 + UV”交错布局（stride 为 8 个 float），法线用于计算漫反射，UV 用于纹理采样。
- **渲染流程**：MVP 变换沿用相机与投影矩阵；法线直接取顶点属性并归一化（本课未引入法线矩阵）。

## 关键文件

- `src/gpu/shader/lightShader.{h,cpp}` — 光照着色器实现
- `src/main.cpp` — 场景初始化、光源参数与立方体顶点数据
- `src/gpu/texture.cpp` — 纹理采样
- `src/ui/Main.qml` — QML 窗口与输入转发

## 构建与运行

```bash
./build.sh -c -b   # 清理并编译
./build.sh         # 编译（如需要）并运行
```

运行后可使用 WASD 移动、按住鼠标右键拖拽观察立方体。
