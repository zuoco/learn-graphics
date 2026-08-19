#include "defaultShader.h"

// ============================================================================
// DefaultShader 实现
// ============================================================================

DefaultShader::DefaultShader() {}
DefaultShader::~DefaultShader() {}

// --------------------------------------------------------------------------
// vertexShader — 顶点着色器
// 管线阶段：VAO 属性读取 → MVP 变换 → 输出裁剪空间坐标
//
// 对每个顶点执行一次，流程：
//   1. 从 VBO 按 location 读取顶点属性（position=0, color=1, uv=2）
//   2. 强制 position.w = 1.0（确保顶点为点坐标而非方向向量）
//   3. 执行 MVP 矩阵乘法：P * V * M * position → 裁剪空间齐次坐标
//   4. 颜色和 UV 直传，不做变换（由光栅化阶段做重心插值）
// --------------------------------------------------------------------------
VsOutput DefaultShader::vertexShader(
	const std::map<uint32_t, BindingDescription>& bindingMap,  // VAO
	const std::map<uint32_t, BufferObject*>& bufferMap,        // VBO
	const uint32_t& index                                      // 当前顶点索引
) {
	VsOutput output;

	// 从 VBO 读取顶点属性（通过 VAO 中记录的 binding 描述符定位数据）
	math::vec4f position = getVector(bindingMap, bufferMap, 0, index);  // location=0 存储的是顶点位置
	position.w = 1.0f;  // // 确保齐次坐标 w 分量为 1.0（点坐标），若 VBO 中存储的 w 不为 1 则在此修正

	math::vec4f color = getVector(bindingMap, bufferMap, 1, index);     // location=1 存储的是顶点颜色

	math::vec2f uv = getVector(bindingMap, bufferMap, 2, index);         // location=2 存储的是纹理坐标

	// MVP 变换：模型空间 → 世界空间 → 观察空间 → 裁剪空间
	// 矩阵乘法从右向左执行，列主序矩阵，与 OpenGL 约定一致
	output.mPosition = mProjectionMatrix * mViewMatrix * mModelMatrix * position;  // 裁剪空间齐次坐标，后续就是 NDC
	output.mColor = color;
	output.mUV = uv;

	return output;
}

// --------------------------------------------------------------------------
// fragmentShader — 片段着色器
// 管线阶段：插值后 VsOutput → 像素坐标 + RGBA 颜色 → 写入 FrameBuffer
//
// 对每个光栅化片元执行一次：
//   1. 将屏幕坐标 float → int（此时 mPosition.xy 已是屏幕像素坐标）
//   2. 记录深度值（当前无深度缓冲，仅预留）
//   3. 将 [0,1] 浮点颜色转为 [0,255] RGBA 字节
// --------------------------------------------------------------------------
void DefaultShader::fragmentShader(const VsOutput& input, FsOutput& output) {
	// 屏幕像素坐标：光栅化阶段已将 mPosition.xy 从 NDC 映射到屏幕整数坐标附近
	output.mPixelPos.x = static_cast<int>(input.mPosition.x);
	output.mPixelPos.y = static_cast<int>(input.mPosition.y);

	// 深度值直传（后续可用于深度缓冲实现）
	output.mDepth = input.mPosition.z;

	// 颜色空间转换：[0.0, 1.0] 浮点 vec4 → [0, 255] 整数 RGBA
	output.mColor = vectorToRGBA(input.mColor);
}
