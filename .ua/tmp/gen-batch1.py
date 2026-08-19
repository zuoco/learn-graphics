import json

# Load extraction results
with open('/home/zcli/learn/learn-graphics-slint/.ua/tmp/ua-file-extract-results-1.json') as f:
    extract = json.load(f)

results_by_path = {r['path']: r for r in extract['results']}

batch_import_data = {
    "22-鼠标操作/application/camera.cpp": ["22-鼠标操作/application/camera.h"],
    "22-鼠标操作/application/camera.h": ["22-鼠标操作/global/base.h", "22-鼠标操作/math/math.h"],
    "22-鼠标操作/application/image.cpp": ["22-鼠标操作/application/image.h", "22-鼠标操作/application/stb_image.h"],
    "22-鼠标操作/application/image.h": ["22-鼠标操作/global/base.h"],
    "22-鼠标操作/application/stb_image.h": [],
    "22-鼠标操作/global/base.h": [],
    "22-鼠标操作/gpu/bufferObject.cpp": ["22-鼠标操作/gpu/bufferObject.h"],
    "22-鼠标操作/gpu/bufferObject.h": ["22-鼠标操作/global/base.h"],
    "22-鼠标操作/gpu/clipper.cpp": ["22-鼠标操作/gpu/clipper.h", "22-鼠标操作/math/math.h"],
    "22-鼠标操作/gpu/clipper.h": ["22-鼠标操作/gpu/dataStructures.h"],
    "22-鼠标操作/gpu/dataStructures.h": ["22-鼠标操作/global/base.h", "22-鼠标操作/math/math.h"],
    "22-鼠标操作/gpu/frameBuffer.cpp": ["22-鼠标操作/gpu/frameBuffer.h"],
    "22-鼠标操作/gpu/frameBuffer.h": ["22-鼠标操作/global/base.h"],
    "22-鼠标操作/gpu/gpu.cpp": ["22-鼠标操作/gpu/clipper.h", "22-鼠标操作/gpu/gpu.h", "22-鼠标操作/gpu/raster.h"],
    "22-鼠标操作/gpu/gpu.h": ["22-鼠标操作/global/base.h", "22-鼠标操作/gpu/bufferObject.h", "22-鼠标操作/gpu/dataStructures.h", "22-鼠标操作/gpu/frameBuffer.h", "22-鼠标操作/gpu/shader.h", "22-鼠标操作/gpu/texture.h", "22-鼠标操作/gpu/vao.h", "22-鼠标操作/math/math.h"],
    "22-鼠标操作/gpu/raster.cpp": ["22-鼠标操作/gpu/dataStructures.h", "22-鼠标操作/gpu/raster.h", "22-鼠标操作/math/math.h"],
    "22-鼠标操作/gpu/raster.h": ["22-鼠标操作/global/base.h", "22-鼠标操作/gpu/dataStructures.h"],
    "22-鼠标操作/gpu/shader.cpp": ["22-鼠标操作/gpu/shader.h"],
    "22-鼠标操作/gpu/shader.h": ["22-鼠标操作/global/base.h", "22-鼠标操作/gpu/bufferObject.h", "22-鼠标操作/gpu/dataStructures.h", "22-鼠标操作/gpu/texture.h"],
    "22-鼠标操作/gpu/shader/defaultShader.cpp": ["22-鼠标操作/gpu/shader/defaultShader.h"],
    "22-鼠标操作/gpu/shader/defaultShader.h": ["22-鼠标操作/gpu/shader.h", "22-鼠标操作/math/math.h"],
    "22-鼠标操作/gpu/shader/textureShader.cpp": ["22-鼠标操作/gpu/shader/textureShader.h"],
    "22-鼠标操作/gpu/shader/textureShader.h": ["22-鼠标操作/gpu/shader.h", "22-鼠标操作/math/math.h"],
    "22-鼠标操作/gpu/texture.cpp": ["22-鼠标操作/gpu/texture.h", "22-鼠标操作/math/math.h"],
    "22-鼠标操作/gpu/texture.h": ["22-鼠标操作/global/base.h", "22-鼠标操作/math/math.h"],
    "22-鼠标操作/gpu/vao.cpp": ["22-鼠标操作/gpu/vao.h"],
    "22-鼠标操作/gpu/vao.h": ["22-鼠标操作/global/base.h", "22-鼠标操作/gpu/dataStructures.h"],
    "22-鼠标操作/main.cpp": ["22-鼠标操作/application/camera.h", "22-鼠标操作/application/image.h", "22-鼠标操作/gpu/dataStructures.h", "22-鼠标操作/gpu/gpu.h", "22-鼠标操作/gpu/shader/textureShader.h", "22-鼠标操作/ui/rendererbridge.h"],
    "22-鼠标操作/math/math.h": ["22-鼠标操作/math/mathFunctions.h", "22-鼠标操作/math/matrix.h", "22-鼠标操作/math/quaternion.h", "22-鼠标操作/math/vector.h"],
    "22-鼠标操作/math/mathFunctions.h": ["22-鼠标操作/global/base.h", "22-鼠标操作/math/matrix.h", "22-鼠标操作/math/vector.h"],
    "22-鼠标操作/math/matrix.h": ["22-鼠标操作/math/vector.h"],
    "22-鼠标操作/math/quaternion.h": ["22-鼠标操作/math/matrix.h", "22-鼠标操作/math/vector.h"],
    "22-鼠标操作/math/vector.h": [],
    "22-鼠标操作/ui/rendererbridge.cpp": ["22-鼠标操作/application/camera.h", "22-鼠标操作/global/base.h", "22-鼠标操作/gpu/frameBuffer.h", "22-鼠标操作/gpu/gpu.h", "22-鼠标操作/ui/rendererbridge.h"],
    "22-鼠标操作/ui/rendererbridge.h": []
}

# Significant classes (2+ methods or 20+ lines)
sig_classes = {}
for r in extract['results']:
    for c in r.get('classes', []):
        methods = len(c.get('methods', []))
        lines = c['endLine'] - c['startLine'] + 1
        if methods >= 2 or lines >= 20:
            key = f"{r['path']}:{c['name']}"
            sig_classes[key] = (r['path'], c)

# Significant functions (10+ lines, excluding stb_image.h)
sig_funcs = {}
for r in extract['results']:
    if 'stb_image' in r['path']:
        continue
    for f in r.get('functions', []):
        lines = f['endLine'] - f['startLine'] + 1
        if lines >= 10:
            key = f"{r['path']}:{f['name']}"
            sig_funcs[key] = (r['path'], f)

# File summaries
file_summaries = {
    "22-鼠标操作/application/camera.cpp": ("Camera 类的核心实现，包含鼠标轨道旋转、平移、滚轮缩放等交互逻辑，以及基于四元数的相机姿态更新算法。", ["camera", "interaction", "quaternion", "orbit-control"]),
    "22-鼠标操作/application/camera.h": ("Camera 类的头文件，定义了支持轨道旋转和平移的交互式相机，包含视图矩阵、投影矩阵及多种输入事件处理接口。", ["camera", "header", "interaction", "3d-math"]),
    "22-鼠标操作/application/image.cpp": ("Image 类的实现，负责从文件加载图像数据（通过 stb_image）并管理像素缓冲区的生命周期。", ["image-loading", "texture-data", "resource-management"]),
    "22-鼠标操作/application/image.h": ("Image 类的头文件，封装了图像的宽高和像素数据指针，提供工厂方法 createImage 和销毁方法。", ["image", "header", "texture-data"]),
    "22-鼠标操作/application/stb_image.h": ("第三方单头文件图像加载库 stb_image，支持 JPEG、PNG、BMP 等多种格式的解码，本项目用于加载纹理贴图。", ["third-party", "image-decoder", "header-only"]),
    "22-鼠标操作/global/base.h": ("全局基础定义头文件，包含 RGBA 颜色结构体和 OpenGL 风格的枚举常量（缓冲区类型、图元类型、深度函数等）。", ["global-config", "type-definition", "constants"]),
    "22-鼠标操作/gpu/bufferObject.cpp": ("BufferObject 的实现，管理 GPU 缓冲区对象的内存分配、数据上传和释放。", ["gpu-buffer", "memory-management"]),
    "22-鼠标操作/gpu/bufferObject.h": ("BufferObject 类的头文件，封装了缓冲区大小和数据指针，模拟 OpenGL 的 VBO/EBO 概念。", ["gpu-buffer", "header", "vbo"]),
    "22-鼠标操作/gpu/clipper.cpp": ("软件裁剪器的核心实现，包含 Sutherland-Hodgman 多边形裁剪算法和背面剔除逻辑，用于图元装配后的视锥裁剪。", ["clipping", "sutherland-hodgman", "cull-face", "gpu-pipeline"]),
    "22-鼠标操作/gpu/clipper.h": ("Clipper 类的头文件，声明了裁剪空间裁剪和背面剔除的接口。", ["clipping", "header", "gpu-pipeline"]),
    "22-鼠标操作/gpu/dataStructures.h": ("GPU 管线核心数据结构定义，包含 BindingDescription（顶点绑定描述）、VsOutput（顶点着色器输出）和 FsOutput（片元着色器输出）。", ["data-structure", "gpu-pipeline", "vertex-data"]),
    "22-鼠标操作/gpu/frameBuffer.cpp": ("FrameBuffer 的实现，管理颜色缓冲区和深度缓冲区的内存分配与释放。", ["framebuffer", "render-target"]),
    "22-鼠标操作/gpu/frameBuffer.h": ("FrameBuffer 类的头文件，封装了帧缓冲的宽高、颜色缓冲、深度缓冲及外部缓冲指针。", ["framebuffer", "header", "render-target"]),
    "22-鼠标操作/gpu/gpu.cpp": ("GPU 类的核心实现（488 行），模拟完整的 OpenGL ES 图形管线，包括缓冲区管理、顶点着色、透视除法、屏幕映射、裁剪、深度测试和混合等阶段。", ["gpu-core", "rendering-pipeline", "software-rasterizer"]),
    "22-鼠标操作/gpu/gpu.h": ("GPU 类的头文件，定义了模拟 GPU 的完整公共接口，包括缓冲区、VAO、着色器、纹理、深度测试、面剔除等 OpenGL 风格 API。", ["gpu-core", "header", "opengl-api"]),
    "22-鼠标操作/gpu/raster.cpp": ("光栅化器的实现，包含线段和三角形的光栅化算法，使用重心坐标进行属性插值。", ["rasterization", "triangle-rasterization", "barycentric-interpolation"]),
    "22-鼠标操作/gpu/raster.h": ("Raster 类的头文件，声明了线段和三角形光栅化及其插值接口。", ["rasterization", "header"]),
    "22-鼠标操作/gpu/shader.cpp": ("Shader 基类的辅助实现，提供从 VBO 绑定中提取顶点属性向量的工具函数 getVector。", ["shader", "vertex-attribute"]),
    "22-鼠标操作/gpu/shader.h": ("Shader 抽象基类的头文件，定义了顶点着色器和片元着色器的虚函数接口，以及颜色转换工具。", ["shader", "header", "abstract-class"]),
    "22-鼠标操作/gpu/shader/defaultShader.cpp": ("DefaultShader 的实现，提供基础的顶点变换（MVP 矩阵）和直接颜色输出的片元着色器。", ["shader", "default-shader", "mvp-transform"]),
    "22-鼠标操作/gpu/shader/defaultShader.h": ("DefaultShader 类的头文件，继承自 Shader，包含模型、视图、投影三个变换矩阵。", ["shader", "header", "default-shader"]),
    "22-鼠标操作/gpu/shader/textureShader.cpp": ("TextureShader 的实现，顶点着色器执行 MVP 变换，片元着色器从纹理采样并与顶点颜色混合。", ["shader", "texture-shader", "texture-sampling"]),
    "22-鼠标操作/gpu/shader/textureShader.h": ("TextureShader 类的头文件，继承自 Shader，额外包含漫反射纹理 ID 属性。", ["shader", "header", "texture-shader"]),
    "22-鼠标操作/gpu/texture.cpp": ("Texture 类的实现，包含纹理数据上传、UV 坐标采样（支持最近邻和双线性过滤）以及 wrap 模式处理。", ["texture", "sampling", "bilinear-filter", "wrap-mode"]),
    "22-鼠标操作/gpu/texture.h": ("Texture 类的头文件，封装了纹理缓冲、尺寸、过滤模式和环绕模式等属性。", ["texture", "header", "sampling"]),
    "22-鼠标操作/gpu/vao.cpp": ("VertexArrayObject 的实现，管理顶点属性绑定映射，模拟 OpenGL 的 VAO 概念。", ["vao", "vertex-attribute", "binding"]),
    "22-鼠标操作/gpu/vao.h": ("VertexArrayObject 类的头文件，维护顶点属性绑定描述的映射表。", ["vao", "header", "vertex-attribute"]),
    "22-鼠标操作/main.cpp": ("程序入口点，初始化 Qt/QML 应用引擎和软件渲染器，设置三角形几何数据、纹理和相机，通过 RendererBridge 将渲染帧传递给 QML 界面。", ["entry-point", "application-setup", "qt-qml"]),
    "22-鼠标操作/math/math.h": ("数学库的聚合头文件，统一引入向量、矩阵、四元数和数学函数模块。", ["math", "header-only", "aggregation"]),
    "22-鼠标操作/math/mathFunctions.h": ("数学函数库（573 行），提供向量运算（加减乘除、点积、叉积、归一化）、矩阵运算（乘法、转置、逆矩阵）、投影矩阵生成（透视/正交）及插值函数。", ["math", "vector-operations", "matrix-operations", "projection"]),
    "22-鼠标操作/math/matrix.h": ("矩阵类型定义头文件，定义了 2x2、3x3、4x4 方阵及对应的数学运算类型别名。", ["math", "matrix", "type-definition"]),
    "22-鼠标操作/math/quaternion.h": ("四元数类型定义及运算实现，包含四元数乘法、归一化、轴角旋转构造及四元数到旋转矩阵的转换。", ["math", "quaternion", "rotation"]),
    "22-鼠标操作/math/vector.h": ("向量类型定义头文件（326 行），定义了 2/3/4 维的 int/float 向量模板及常用类型别名（vec2f, vec3f, vec4f 等）。", ["math", "vector", "type-definition", "template"]),
    "22-鼠标操作/ui/rendererbridge.cpp": ("RendererBridge 的实现，作为 Qt/QML 与软件渲染器之间的桥梁，处理渲染循环（tick）、鼠标/键盘输入转发和帧图像提供。", ["ui-bridge", "qt-qml", "input-handling", "render-loop"]),
    "22-鼠标操作/ui/rendererbridge.h": ("RendererBridge 和 FrameImageProvider 类的头文件，定义了 QML 可访问的渲染桥接接口，包括输入事件槽和帧图像提供器。", ["ui-bridge", "header", "qt-qml"]),
}

nodes = []
edges = []

# Create file nodes
for path in sorted(batch_import_data.keys()):
    r = results_by_path.get(path)
    summary, tags = file_summaries.get(path, ("代码文件。", ["code"]))
    
    if 'stb_image' in path:
        complexity = 'complex'
        tags = ["third-party", "image-decoder", "header-only"]
    elif r:
        lines = r.get('nonEmptyLines', 0)
        if lines > 200:
            complexity = 'complex'
        elif lines > 50:
            complexity = 'moderate'
        else:
            complexity = 'simple'
    else:
        complexity = 'simple'
    
    nodes.append({
        "id": f"file:{path}",
        "type": "file",
        "name": path.split('/')[-1],
        "filePath": path,
        "summary": summary,
        "tags": tags,
        "complexity": complexity
    })

# Create class nodes for significant classes
class_node_ids = {}
for key, (path, c) in sorted(sig_classes.items()):
    node_id = f"class:{path}:{c['name']}"
    class_node_ids[key] = node_id
    methods = c.get('methods', [])
    props = c.get('properties', [])
    lines = c['endLine'] - c['startLine'] + 1
    
    if 'Camera' in c['name']:
        summary = "交互式相机类，支持轨道旋转、平移和滚轮缩放，使用四元数管理姿态，输出视图和投影矩阵。"
        tags = ["camera", "interaction", "quaternion", "orbit-control"]
    elif 'GPU' == c['name']:
        summary = "软件 GPU 核心类（单例），模拟完整的 OpenGL ES 图形管线，管理缓冲区、VAO、着色器、纹理，并执行顶点处理、光栅化、深度测试和混合。"
        tags = ["gpu-core", "singleton", "rendering-pipeline", "opengl-api"]
    elif 'Clipper' in c['name']:
        summary = "图元裁剪器类，实现 Sutherland-Hodgman 多边形裁剪算法和背面剔除，处理视锥体裁剪。"
        tags = ["clipping", "sutherland-hodgman", "cull-face"]
    elif 'Raster' in c['name']:
        summary = "光栅化器类，将线段和三角形图元转换为片元，使用重心坐标进行属性插值。"
        tags = ["rasterization", "barycentric-interpolation"]
    elif 'Shader' == c['name']:
        summary = "着色器抽象基类，定义顶点着色器和片元着色器的虚函数接口，提供顶点属性提取工具。"
        tags = ["shader", "abstract-class", "gpu-pipeline"]
    elif 'Texture' in c['name']:
        summary = "纹理类，管理纹理数据的上传、采样（支持最近邻和双线性过滤）以及 UV 环绕模式。"
        tags = ["texture", "sampling", "bilinear-filter"]
    elif 'VertexArrayObject' in c['name']:
        summary = "顶点数组对象类，维护顶点属性绑定描述的映射表，模拟 OpenGL VAO。"
        tags = ["vao", "vertex-attribute", "binding"]
    elif 'RendererBridge' in c['name']:
        summary = "Qt/QML 与软件渲染器的桥接类，管理渲染循环、输入事件转发和帧数据传递。"
        tags = ["ui-bridge", "qt-qml", "render-loop"]
    elif 'FrameImageProvider' in c['name']:
        summary = "QML 图像提供器，将渲染帧缓冲转换为 QML 可显示的 QImage。"
        tags = ["ui-bridge", "qt-qml", "image-provider"]
    elif 'BufferObject' in c['name']:
        summary = "GPU 缓冲区对象类，管理顶点/索引数据的内存分配和上传。"
        tags = ["gpu-buffer", "memory-management"]
    elif 'FrameBuffer' in c['name']:
        summary = "帧缓冲类，管理颜色缓冲和深度缓冲的内存分配与生命周期。"
        tags = ["framebuffer", "render-target"]
    elif 'Image' in c['name']:
        summary = "图像类，封装像素数据的宽高和指针，用于纹理加载。"
        tags = ["image", "texture-data"]
    elif 'RGBA' in c['name']:
        summary = "RGBA 颜色结构体，按 BGRA 顺序存储 32 位颜色值。"
        tags = ["color", "data-structure"]
    elif 'quat' in c['name']:
        summary = "四元数结构体，支持轴角构造、乘法、归一化和到旋转矩阵的转换。"
        tags = ["quaternion", "rotation", "math"]
    elif 'BindingDescription' in c['name']:
        summary = "顶点绑定描述结构体，记录 VBO ID、元素大小、步长和偏移。"
        tags = ["data-structure", "vertex-binding"]
    elif 'VsOutput' in c['name']:
        summary = "顶点着色器输出结构体，包含裁剪空间位置、颜色、UV 和 1/W 透视校正因子。"
        tags = ["data-structure", "vertex-output", "gpu-pipeline"]
    elif 'FsOutput' in c['name']:
        summary = "片元着色器输出结构体，包含像素位置、深度值和颜色。"
        tags = ["data-structure", "fragment-output", "gpu-pipeline"]
    else:
        summary = f"{c['name']} 类。"
        tags = ["code"]
    
    complexity = 'complex' if lines > 100 or len(methods) > 10 else ('moderate' if lines > 30 or len(methods) > 3 else 'simple')
    
    nodes.append({
        "id": node_id,
        "type": "class",
        "name": c['name'],
        "filePath": path,
        "lineRange": [c['startLine'], c['endLine']],
        "summary": summary,
        "tags": tags,
        "complexity": complexity
    })

# Create function nodes for significant functions
func_node_ids = {}
for key, (path, f) in sorted(sig_funcs.items()):
    node_id = f"function:{path}:{f['name']}"
    func_node_ids[key] = node_id
    lines = f['endLine'] - f['startLine'] + 1
    
    if 'drawElement' in f['name']:
        summary = "GPU 绘制元素的主入口（125 行），执行完整的渲染管线：顶点着色、透视除法、屏幕映射、裁剪、光栅化、深度测试和混合写入帧缓冲。"
        tags = ["rendering", "draw-call", "gpu-pipeline"]
    elif 'sutherlandHodgman' in f['name']:
        summary = "Sutherland-Hodgman 多边形裁剪算法实现，对三角形逐面进行裁剪，输出裁剪后的多边形顶点。"
        tags = ["clipping", "algorithm", "sutherland-hodgman"]
    elif 'rasterizeLine' in f['name']:
        summary = "线段光栅化算法（Bresenham），遍历线段上的像素并插值属性（颜色、UV、深度）。"
        tags = ["rasterization", "bresenham", "line-drawing"]
    elif 'rasterizeTriangle' in f['name']:
        summary = "三角形光栅化算法，使用包围盒遍历和重心坐标测试确定片元，并进行属性插值。"
        tags = ["rasterization", "triangle", "bounding-box"]
    elif 'getColor' in f['name']:
        summary = "纹理采样函数（60 行），根据 UV 坐标从纹理缓冲中采样颜色，支持最近邻和双线性过滤以及多种环绕模式。"
        tags = ["texture", "sampling", "bilinear-filter"]
    elif 'onMouseMove' in f['name']:
        summary = "鼠标移动事件处理（39 行），根据当前模式（轨道旋转或平移）更新相机姿态或位置。"
        tags = ["input-handling", "mouse", "camera-control"]
    elif 'prepare' in f['name']:
        summary = "场景准备函数（72 行），创建相机、着色器、纹理，设置三角形顶点数据（位置、颜色、UV）并配置 VAO/VBO/EBO。"
        tags = ["setup", "scene-initialization", "vertex-data"]
    elif 'tick' in f['name']:
        summary = "渲染循环核心函数（33 行），调用 render() 并将帧缓冲数据转换为 QImage，通过信号发送给 QML 界面。"
        tags = ["render-loop", "frame-update", "qt-qml"]
    elif 'depthTest' in f['name']:
        summary = "深度测试函数（33 行），根据当前深度比较函数判断片元是否通过深度测试。"
        tags = ["depth-test", "gpu-pipeline"]
    elif 'interpolantTriangle' in f['name']:
        summary = "三角形重心坐标插值函数，计算给定点在三角形内的属性（颜色、UV、深度、1/W）。"
        tags = ["interpolation", "barycentric", "rasterization"]
    elif 'trim' in f['name']:
        summary = "视锥体裁剪准备函数（26 行），将顶点变换到裁剪空间并进行透视除法和屏幕映射。"
        tags = ["clipping", "viewport-transform"]
    elif 'cullFace' in f['name']:
        summary = "背面剔除函数（35 行），根据三角形朝向（顺时针/逆时针）和剔除模式决定是否丢弃图元。"
        tags = ["cull-face", "back-face", "gpu-pipeline"]
    elif 'update' in f['name'] and 'camera' in path:
        summary = "相机状态更新函数（26 行），根据键盘输入的平移方向和速度更新相机位置，重新计算视图矩阵。"
        tags = ["camera", "update", "keyboard-input"]
    elif 'main' in f['name']:
        summary = "程序主函数（32 行），初始化 Qt 应用、GPU 表面、场景数据，创建 QML 引擎和渲染桥接，启动事件循环。"
        tags = ["entry-point", "main", "application-setup"]
    elif 'render' in f['name'] and 'main' in path:
        summary = "渲染函数（12 行），设置着色器的视图/投影矩阵和纹理，清屏后绘制三角形。"
        tags = ["rendering", "draw-call"]
    elif 'doClipSpace' in f['name']:
        summary = "裁剪空间裁剪入口（46 行），对图元列表执行裁剪并输出裁剪后的三角形。"
        tags = ["clipping", "gpu-pipeline"]
    elif 'intersect' in f['name']:
        summary = "线段与裁剪平面求交函数，计算交点并在两个顶点间插值属性。"
        tags = ["clipping", "intersection", "interpolation"]
    elif 'rasterize' in f['name'] and 'Triangle' not in f['name'] and 'Line' not in f['name']:
        summary = "光栅化入口函数（17 行），根据绘制模式（线段或三角形）分发到对应的光栅化算法。"
        tags = ["rasterization", "dispatch"]
    elif 'interpolantLine' in f['name']:
        summary = "线段属性插值函数，根据目标点在线段上的位置插值颜色、UV 和深度。"
        tags = ["interpolation", "line", "rasterization"]
    elif 'getPanDirectionBit' in f['name']:
        summary = "将平移方向映射到位标志的工具函数，用于键盘方向键的组合状态管理。"
        tags = ["input-handling", "utility"]
    elif 'onWheelScroll' in f['name']:
        summary = "鼠标滚轮事件处理（22 行），根据滚轮增量调整相机与目标点的距离（缩放）。"
        tags = ["input-handling", "scroll", "zoom"]
    elif 'quatToMat4' in f['name']:
        summary = "四元数转 4x4 旋转矩阵的实现（19 行）。"
        tags = ["quaternion", "matrix", "rotation"]
    elif 'RendererBridge' in f['name'] and 'cpp' in path:
        summary = "RendererBridge 构造函数（11 行），初始化渲染定时器并连接信号槽。"
        tags = ["constructor", "qt-qml"]
    elif 'getVector' in f['name']:
        summary = "从 VBO 绑定中提取指定属性位置的顶点数据向量（36 行）。"
        tags = ["vertex-attribute", "shader-utility"]
    elif 'vertexShader' in f['name']:
        summary = "顶点着色器实现，执行 MVP 矩阵变换并传递颜色/UV 属性。"
        tags = ["shader", "vertex-shader", "mvp-transform"]
    elif 'fragmentShader' in f['name']:
        summary = "片元着色器实现，从纹理采样并输出最终颜色。"
        tags = ["shader", "fragment-shader", "texture-sampling"]
    elif 'vertexShaderStage' in f['name']:
        summary = "顶点着色阶段（19 行），遍历索引数组调用着色器处理每个顶点。"
        tags = ["gpu-pipeline", "vertex-processing"]
    elif 'setBufferData' in f['name'] and 'bufferObject' in path:
        summary = "缓冲区数据上传函数（13 行），分配内存并拷贝数据到缓冲区对象。"
        tags = ["gpu-buffer", "data-upload"]
    elif 'setBufferData' in f['name'] and 'texture' in path:
        summary = "纹理数据上传函数（18 行），将图像数据拷贝到纹理缓冲区。"
        tags = ["texture", "data-upload"]
    elif 'checkWrap' in f['name']:
        summary = "UV 坐标环绕模式处理函数（17 行），支持 repeat、mirror 和 clamp 三种模式。"
        tags = ["texture", "wrap-mode"]
    elif 'setParameter' in f['name']:
        summary = "纹理参数设置函数（15 行），配置过滤模式和环绕模式。"
        tags = ["texture", "configuration"]
    elif 'set' in f['name'] and 'vao' in path:
        summary = "设置顶点属性绑定描述（12 步），将绑定信息存入 VAO 映射表。"
        tags = ["vao", "vertex-binding"]
    elif 'print' in f['name'] and 'vao' in path:
        summary = "打印 VAO 绑定信息的调试函数（10 行）。"
        tags = ["debug", "vao"]
    elif 'FrameBuffer' in f['name'] and 'cpp' in path:
        summary = "FrameBuffer 构造函数（17 行），分配颜色缓冲和深度缓冲的内存。"
        tags = ["constructor", "framebuffer"]
    elif 'RGBA' in f['name']:
        summary = "RGBA 颜色默认构造函数（11 行），初始化为白色不透明。"
        tags = ["constructor", "color"]
    elif 'blend' in f['name']:
        summary = "颜色混合函数（16 行），将片元颜色与帧缓冲中的颜色进行 alpha 混合。"
        tags = ["blending", "alpha", "gpu-pipeline"]
    elif 'perspectiveDivision' in f['name']:
        summary = "透视除法（11 行），将裁剪空间坐标除以 w 分量转换到 NDC 空间。"
        tags = ["perspective-division", "gpu-pipeline"]
    elif 'bufferData' in f['name']:
        summary = "缓冲区数据管理（20 行），根据缓冲区类型将数据上传到对应的 VBO 或 EBO。"
        tags = ["gpu-buffer", "data-management"]
    elif 'enable' in f['name'] and 'gpu' in path:
        summary = "启用 GPU 状态（16 行），支持面剔除、深度测试、深度写入和混合等功能开关。"
        tags = ["gpu-state", "configuration"]
    elif 'disable' in f['name']:
        summary = "禁用 GPU 状态（16 行），与 enable 对应的功能关闭接口。"
        tags = ["gpu-state", "configuration"]
    elif 'deleteBuffer' in f['name']:
        summary = "删除缓冲区对象（11 行），释放内存并从映射表中移除。"
        tags = ["gpu-buffer", "cleanup"]
    elif 'deleteVertexArray' in f['name']:
        summary = "删除顶点数组对象（11 行），释放内存并从映射表中移除。"
        tags = ["vao", "cleanup"]
    elif 'deleteTexture' in f['name']:
        summary = "删除纹理对象（11 行），释放内存并从映射表中移除。"
        tags = ["texture", "cleanup"]
    elif 'vertexAttributePointer' in f['name']:
        summary = "设置顶点属性指针（14 行），将绑定描述写入当前 VAO。"
        tags = ["vertex-attribute", "vao"]
    elif 'texImage2D' in f['name']:
        summary = "纹理图像上传（12 行），将像素数据写入当前绑定的纹理对象。"
        tags = ["texture", "data-upload"]
    elif 'texParameter' in f['name']:
        summary = "纹理参数设置（12 行），配置过滤和环绕模式。"
        tags = ["texture", "configuration"]
    elif 'defaultShader' in path and 'vertexShader' in f['name']:
        summary = "默认顶点着色器（22 行），执行模型-视图-投影矩阵变换。"
        tags = ["shader", "vertex-shader", "default"]
    elif 'textureShader' in path and 'vertexShader' in f['name']:
        summary = "纹理顶点着色器（22 行），执行 MVP 变换并传递 UV 坐标。"
        tags = ["shader", "vertex-shader", "texture"]
    elif 'textureShader' in path and 'fragmentShader' in f['name']:
        summary = "纹理片元着色器（13 行），从漫反射纹理采样颜色。"
        tags = ["shader", "fragment-shader", "texture"]
    elif '~GPU' in f['name']:
        summary = "GPU 析构函数（20 行），清理所有缓冲区、VAO、纹理和帧缓冲资源。"
        tags = ["destructor", "cleanup", "gpu"]
    else:
        summary = f"{f['name']} 函数实现。"
        tags = ["code"]
    
    complexity = 'complex' if lines > 50 else ('moderate' if lines > 20 else 'simple')
    
    nodes.append({
        "id": node_id,
        "type": "function",
        "name": f['name'],
        "filePath": path,
        "lineRange": [f['startLine'], f['endLine']],
        "summary": summary,
        "tags": tags,
        "complexity": complexity
    })

# Create edges

# 1. Import edges (all from batchImportData)
for source_path, imports in batch_import_data.items():
    for target_path in imports:
        edges.append({
            "source": f"file:{source_path}",
            "target": f"file:{target_path}",
            "type": "imports",
            "direction": "forward",
            "weight": 0.7
        })

# 2. Contains edges (file -> class/function)
for key, (path, c) in sig_classes.items():
    node_id = class_node_ids[key]
    edges.append({
        "source": f"file:{path}",
        "target": node_id,
        "type": "contains",
        "direction": "forward",
        "weight": 1.0
    })

for key, (path, f) in sig_funcs.items():
    node_id = func_node_ids[key]
    edges.append({
        "source": f"file:{path}",
        "target": node_id,
        "type": "contains",
        "direction": "forward",
        "weight": 1.0
    })

# 3. Export edges for classes (exported classes)
for r in extract['results']:
    path = r['path']
    for c in r.get('classes', []):
        key = f"{path}:{c['name']}"
        if key in class_node_ids:
            edges.append({
                "source": f"file:{path}",
                "target": class_node_ids[key],
                "type": "exports",
                "direction": "forward",
                "weight": 0.8
            })

# 4. Export edges for significant exported functions
for r in extract['results']:
    path = r['path']
    if 'stb_image' in path:
        continue
    for f in r.get('functions', []):
        lines = f['endLine'] - f['startLine'] + 1
        if lines >= 10:
            key = f"{path}:{f['name']}"
            if key in func_node_ids:
                edges.append({
                    "source": f"file:{path}",
                    "target": func_node_ids[key],
                    "type": "exports",
                    "direction": "forward",
                    "weight": 0.8
                })

# 5. Cross-file calls (from callGraph where callee is in another file)
# Map function names to their file paths
func_to_file = {}
for key, (path, f) in sig_funcs.items():
    func_to_file[f['name']] = path

# Also add class names
for key, (path, c) in sig_classes.items():
    func_to_file[c['name']] = path

for r in extract['results']:
    source_path = r['path']
    for cg in r.get('callGraph', []):
        caller = cg['caller']
        callee = cg['callee']
        # Only emit if callee is a known function in another file
        if callee in func_to_file:
            target_path = func_to_file[callee]
            if target_path != source_path:
                caller_key = f"{source_path}:{caller}"
                callee_key = f"{target_path}:{callee}"
                if caller_key in func_node_ids and callee_key in func_node_ids:
                    edges.append({
                        "source": func_node_ids[caller_key],
                        "target": func_node_ids[callee_key],
                        "type": "calls",
                        "direction": "forward",
                        "weight": 0.8
                    })

# Deduplicate edges
seen = set()
unique_edges = []
for e in edges:
    key = (e['source'], e['target'], e['type'])
    if key not in seen:
        seen.add(key)
        unique_edges.append(e)
edges = unique_edges

print(f"Total nodes: {len(nodes)}")
print(f"Total edges: {len(edges)}")
print(f"Import edges: {sum(1 for e in edges if e['type'] == 'imports')}")
print(f"Contains edges: {sum(1 for e in edges if e['type'] == 'contains')}")
print(f"Exports edges: {sum(1 for e in edges if e['type'] == 'exports')}")
print(f"Calls edges: {sum(1 for e in edges if e['type'] == 'calls')}")

# Split into parts
if len(nodes) <= 60 and len(edges) <= 120:
    # Single file
    with open('/home/zcli/learn/learn-graphics-slint/.ua/intermediate/batch-1.json', 'w') as f:
        json.dump({"nodes": nodes, "edges": edges}, f, ensure_ascii=False, indent=2)
    print("Written as single file")
else:
    # Split into 2 parts
    sorted_files = sorted(batch_import_data.keys())
    mid = len(sorted_files) // 2
    part1_files = set(sorted_files[:mid])
    part2_files = set(sorted_files[mid:])
    
    for part_idx, part_files in enumerate([part1_files, part2_files], 1):
        part_nodes = [n for n in nodes if n.get('filePath', n['id'].split(':')[1] if ':' in n['id'] else '') in part_files or n['id'].startswith('file:') and n['filePath'] in part_files]
        # For class/function nodes, check filePath
        part_nodes = [n for n in nodes if n.get('filePath', '') in part_files]
        part_edges = [e for e in edges if any(n['id'] == e['source'] for n in part_nodes) or any(n['id'] == e['source'] for n in part_nodes)]
        
        out_path = f'/home/zcli/learn/learn-graphics-slint/.ua/intermediate/batch-1-part-{part_idx}.json'
        with open(out_path, 'w') as f:
            json.dump({"nodes": part_nodes, "edges": part_edges}, f, ensure_ascii=False, indent=2)
        print(f"Part {part_idx}: {len(part_nodes)} nodes, {len(part_edges)} edges")
