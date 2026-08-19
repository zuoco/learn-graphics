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
	// 1/w： 其中 `w` 是裁剪空间坐标的 `w`（透视矩阵保证 `w = -z_view`）
	// z_view 是视图空间（View Space / 相机空间）中的 z 坐标，也就是以相机为原点的坐标系里，物体在相机前方/后方的位置。
	// 视图空间的约定（OpenGL 右手系）：
	//    原点 = 相机位置
	//    相机朝 -Z 方向看
	//    相机前方的物体 z_view < 0，后方的 z_view > 0
	float mOneOverW{ 0.0f };

	math::vec4f mPosition{ 0.0f, 0.0f, 0.0f, 1.0f };
	math::vec4f mColor;
	math::vec2f mUV;
};

struct FsOutput {
	math::vec2i mPixelPos;
	float mDepth;
	RGBA mColor;
};
