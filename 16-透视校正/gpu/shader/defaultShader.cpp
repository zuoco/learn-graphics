#include "defaultShader.h"
#include <cstdlib>
#include <iostream>

DefaultShader::DefaultShader() {}
DefaultShader::~DefaultShader() {}

VsOutput DefaultShader::vertexShader(
	const std::map<uint32_t, BindingDescription>& bindingMap, // VAO
	const std::map<uint32_t, BufferObject*>& bufferMap,       // VBO
	const uint32_t& index                                     // 顶点索引
)
{
	VsOutput output;

	// 1. 读取顶点位置：[x, y, z, 0]
	math::vec4f position = getVector(bindingMap, bufferMap, 0, index);
	position.w = 1.0f;

	// 2. 读取顶点颜色：[r, g, b, 0]
	math::vec4f color = getVector(bindingMap, bufferMap, 1, index);

	// 3. 读取顶点 UV：[u, v, 0, 0]
	math::vec2f uv = getVector(bindingMap, bufferMap, 2, index);

	// 4. 顶点着色器的核心变换： 把模型的顶点从局部坐标一路变换到裁剪空间
	// 模型 -> 世界 -> 相机 -> 裁剪空间
	// 数学上：
	// mPosition = mProjectionMatrix · ( mViewMatrix · ( mModelMatrix · p ) )
	//               └────── 投影 ──────┘   └─── 视图 ───┘   └─── 模型 ───┘
    // 代码上的顺序：
    // ((mProjectionMatrix * mViewMatrix) * mModelMatrix) * position
	output.mPosition = mProjectionMatrix * mViewMatrix * mModelMatrix * position;

    // 代码执行上等价于：
	// math::mat4f mat1 = mProjectionMatrix * mViewMatrix;
	// math::mat4f mat2 = mat1 * mModelMatrix;
	// output.mPosition = mat2 * position;

	output.mColor = color;
	output.mUV = uv;

	return output;
}

// 片段着色器（Fragment Shader）：
// 接收光栅化输出的一个片段（此时 mPosition 已是像素坐标，属性已完成透视恢复），
// 输出最终写入帧缓冲的像素信息：像素位置、深度、RGBA 颜色
void DefaultShader::fragmentShader(const VsOutput& input, FsOutput& output) {
	// 像素位置：管线中 mPosition 已由 NDC 映射为像素坐标，直接取整
	output.mPixelPos.x = static_cast<int>(input.mPosition.x);
	output.mPixelPos.y = static_cast<int>(input.mPosition.y);
	// 深度：NDC 深度（范围 [0,1]），用于深度测试
	output.mDepth = input.mPosition.z;
	// 颜色：vec4 (R,G,B,A) → RGBA 结构体，写入帧缓冲
	output.mColor = vectorToRGBA(input.mColor);
}
