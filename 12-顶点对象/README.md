# 12-顶点对象

本章引入 **VBO（Vertex Buffer Object）** 和 **VAO（Vertex Array Object）** 的抽象，模拟 OpenGL 的顶点数据管理方式。

## VBO — 顶点缓冲对象

**一块 GPU 可访问的原始字节缓冲区。**   
VBO 只负责保存顶点数据（位置、法线、颜色、UV 等），并不描述这些数据代表什么，也不知道如何解释这些字节。

```cpp
class BufferObject {
    byte*   mBuffer;      // 原始字节数据
    size_t  mBufferSize;  // 字节数
};
```

现代渲染中，一个顶点通常不只有位置: 
```c++
struct Vertex
{
    // 位置
    glm::vec3 position;  

    // 法线
    glm::vec3 normal;

    // 颜色
    glm::vec4 color;

    // 纹理坐标
    glm::vec2 texCoord;

    // 切线
    glm::vec3 tangent;
};
```
>此时只有 x, y, z, 没有w, Projection之后 w 才有意义      
w 是渲染管线为了进行齐次变换和透视投影临时引入的，在 Vertex Shader → Clip Space 阶段产生并发挥作用。    
从顶点数据进入 Vertex Shader（顶点着色器）之后，为了进行齐次坐标变换而引入的。      
顶点数据（Vertex Buffer）里面通常没有 w, Vertex Shader 中通过构造 vec4(x,y,z,1) 引入 w     
Projection Matrix 变换后，w 被重新计算，成为透视除法的关键     




## VAO — 顶点数组对象
VAO 是顶点输入状态对象（Vertex Array Object），它记录顶点属性布局（Vertex Layout），描述 GPU 如何从一个或多个 VBO 中读取顶点数据。

```cpp
// 用于描述顶点属性读取方式的结构体
// 每个 BindingDescription 描述一个顶点属性（如 position、color、UV）
struct BindingDescription {
	uint32_t	mVboId{ 0 };    // VBO ID： 从那个VBO中读取
	size_t		mItemSize{ 0 }; // 从VBO中读取几个float的数据
	size_t		mStride{ 0 };   // 下一个顶点属性距离 mOffset 的距离
	size_t		mOffset{ 0 };   // 从VBO的哪个位置开始读取
};

class VertexArrayObject {
    std::map<uint32_t, BindingDescription> mBindingMap;
};
```

## 本章要点

- 将顶点数据的**存储**（VBO）与**描述**（VAO）分离
- `BindingDescription` 定义了如何从 VBO 中读取一个顶点属性
- 为后续章节的绘制管线（Ch14）奠定数据抽象基础

## 构建运行

```bash
./build.sh       # 配置 + 编译 + 运行
./build.sh -n    # 仅编译
```
