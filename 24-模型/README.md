# 24-模型：CPU 软件渲染器中的模型加载

> 本课程用 assimp 从文件加载 3D 模型（glTF/FBX/OBJ），遍历场景图并为每个 mesh 建立顶点/索引缓冲，最终渲染出霸王龙模型。
> 核心代码: application/model.

## 核心要点

- **模型导入**：assimp 后处理 `aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenNormals`，统一为带法线的三角形网格 — `model.cpp`（`read`）
- **场景图遍历**：递归 `aiNode` 树，节点局部矩阵沿树累乘 `preMatrix × mLocalMatrix` — `model.cpp`（`processNode` / `Mesh::draw`）
- **顶点/索引缓冲**：assimp 平行数组转交错 `Vertex{position, normal, texCoords}`（stride 32B），`aiFace` 索引入 EBO，**每 mesh 独立一套 VAO/VBO/EBO** — `model.cpp`（`processMesh` / `Mesh` 构造）
- **模型矩阵**：`M = T × R × S`（缩放 0.1 适配超大模型 + 绕 Y 轴旋转 + 平移） — `main.cpp`（`transform`）
- **矩阵转换**：assimp 行主序矩阵逐行传入 `set()`，与渲染器列主序存储等价，无需转置 — `model.cpp`（`getMat4f`）
- **纹理加载**：`AI_MATKEY_TEXTURE` 取漫反射贴图 + 路径缓存 + glTF 嵌入式纹理内存解码（`GetEmbeddedTexture` + `stbi_load_from_memory`） — `model.cpp`（`processTexture` / `createTexture`）
- **绘制集成**：逐 mesh 更新模型矩阵与纹理 uniform，启用背面剔除 `CULL_FACE` — `model.cpp`（`Mesh::draw`）/ `main.cpp`（`prepare`）

## 关键文件

- `application/model.{h,cpp}` — assimp 加载、场景图遍历、每 mesh 缓冲
- `application/image.cpp` — 纹理解码
- `gpu/shader/lightShader.{h,cpp}` — 顶点/片元着色器
- `main.cpp` — 模型矩阵链、光源参数、模型路径
- `ui/Main.qml` — 窗口与输入转发

## 构建与运行

```bash
./build.sh   # 编译并运行
```

WASD 移动相机、鼠标左键拖拽观察。默认加载 `assets/model/dinosaur/source/Rampaging T-Rex.glb`（纹理内嵌），可改 `main.cpp` 中预留的备选模型：`Fist Fight B.fbx`、`bag/backpack.obj`。
