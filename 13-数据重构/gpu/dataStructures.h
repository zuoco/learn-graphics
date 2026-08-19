#pragma once
#include "../global/base.h"
#include "../math/math.h"


// VAO 中用于描述顶点属性读取方式的结构体
// 每个 BindingDescription 描述一个顶点属性（如 position、color、UV）
struct BindingDescription {
	uint32_t	mVboId{ 0 };    // VBO ID： 从那个VBO中读取
	size_t		mItemSize{ 0 }; // 从VBO中读取几个float的数据
	size_t		mStride{ 0 };   // 下一个顶点属性距离 mOffset 的距离
	size_t		mOffset{ 0 };   // 从VBO的哪个位置开始读取
};

struct VsOutput {
	math::vec4f mPosition{ 0.0f, 0.0f, 0.0f, 1.0f };
	math::vec4f mColor;//此处颜色改为0.0-1.0之间表达0-255的量
	math::vec2f mUV;
};

struct FsOutput {
	math::vec2i mPixelPos;
	float mDepth;
	RGBA mColor;//此处使用0-255来进行颜色显示
};
