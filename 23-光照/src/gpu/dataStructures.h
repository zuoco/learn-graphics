#pragma once
#include "../global/base.h"
#include "../math/math.h"

//VAO之中，用于描述属性读取方式的Description
struct BindingDescription {
	uint32_t	mVboId{ 0 };
	size_t		mItemSize{ 0 };
	size_t		mStride{ 0 };
	size_t		mOffset{ 0 };
};


//
// VsOutput 相当于 GPU 里常说的 “varying” 数据：
// 它是顶点着色器的输出，也是片元着色器的输入，负责把每个顶点的属性在光栅化后变成每个像素的属性。
// 渲染管线的各阶段都拿同一个结构体做载体，从头到尾传下去。
//
// 在顶点阶段：一个 VsOutput 就是一个定点的数据.    
// 光栅化之后：一个 VsOutput  就是一个片元（像素）
//
struct VsOutput {
	float mOneOverW{ 0.0f };                                         //  顶点裁剪坐标 w 的倒数, 透视矫正时是使用
	math::vec4f mPosition{ 0.0f, 0.0f, 0.0f, 1.0f };       // 
	math::vec4f mColor;                                              // 此处颜色改为 0.0-1.0 之间表达 0-255 的量
	math::vec3f mNormal;                                             // 顶点 (像素) 的表面法线向量
	math::vec2f mUV;                                                 // 
};

struct FsOutput {
	math::vec2i mPixelPos;
	float mDepth;
	RGBA mColor;//此处使用 0-255 来进行颜色显示
};

// 
// GPU / 图形学里说的 varying 数据，可以先把它理解成：
// 由 Vertex Shader 为每个顶点计算，然后在三角形内部由 GPU 自动插值，最终传递给 Fragment Shader 的数据。
// 它是 Vertex Shader → Fragment Shader 之间非常重要的一类数据。
//
// 为什么叫 varying？ 因为这个数据在一个三角形内部是变化的（varying）。
// 例如一个三角形三个顶点：
//
// 顶点 A：颜色 = 红色
// 顶点 B：颜色 = 绿色
// 顶点 C：颜色 = 蓝色
//
// Vertex Shader 输出三个顶点各自的颜色：
// A → (1, 0, 0)
// B → (0, 1, 0)
// C → (0, 0, 1)
//
// GPU 光栅化之后，并不是简单地把这三个颜色直接传给 Fragment Shader, 而是计算三角形内部每一个 Fragment 的颜色，
// GPU 会根据它在三角形中的位置进行插值, 也就是 定点着色 --> 光栅化 --> 片元着色。    
//


