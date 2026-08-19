#pragma once
#include "../global/base.h"
#include "../math/math.h"

// ============================================================================
// dataStructures.h — 软件渲染管线核心数据结构
// ============================================================================

// BindingDescription — VAO 中的顶点属性读取描述符
// 对应 OpenGL 的 glVertexAttribPointer 参数组合，描述如何从 VBO 中解包单个顶点属性
struct BindingDescription {
	uint32_t	mVboId{ 0 };     // 绑定到哪个 VBO 的 ID
	size_t		mItemSize{ 0 };  // 单个属性的分量数（如 vec3 → 3, vec2 → 2, float → 1）
	size_t		mStride{ 0 };    // 跨步：相邻两个顶点起始位置之间的字节间距
	size_t		mOffset{ 0 };    // 偏移：该属性在单个顶点数据块内的起始字节位置
};

// VsOutput — 顶点着色器输出（同时也是光栅化器的输入）
// 每个顶点经 Vertex Shader 处理后产出一个 VsOutput，随后由光栅化器对三角形内像素做重心插值
struct VsOutput {
	// 裁剪空间齐次坐标 (x,y,z,w)
	// 经 perspectiveDivision 后变为 NDC (−1~1)
	// 经 screenMapping 后变为屏幕像素坐标
	math::vec4f mPosition{ 0.0f, 0.0f, 0.0f, 1.0f }; 
	                               
	math::vec4f mColor;    // 逐顶点颜色，范围 [0.0, 1.0] 浮点数（光栅化时重心插值）
	math::vec2f mUV;       // 纹理坐标 (u, v)，光栅化时重心插值
};

// FsOutput — 片段着色器输出（写入 FrameBuffer）
// Fragment Shader 对每个片元计算后填充此结构体，随后写入 FrameBuffer 对应像素
struct FsOutput {
	math::vec2i mPixelPos;   // 片元对应的屏幕像素整数坐标 (x, y)
	float       mDepth;      // 深度值（当前无深度缓冲，字段预留）
	RGBA        mColor;      // 最终像素颜色，RGBA 四个 byte 分量，范围 0~255
};
