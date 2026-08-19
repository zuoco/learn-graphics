#pragma once
#include "../shader.h"
#include "../../math/math.h"

// ============================================================================
// DefaultShader — 默认着色器实现
//
// 继承 Shader 抽象基类，实现标准的 MVP 变换管线：
//   1. vertexShader  — 从 VBO 读取顶点属性，应用 MVP 矩阵变换，输出裁剪空间坐标
//   2. fragmentShader — 将光栅化器插值后的颜色转为 RGBA 字节写入帧缓冲
//
// 使用方式：
//   1. 创建 DefaultShader 实例
//   2. 设置 mModelMatrix / mViewMatrix / mProjectionMatrix
//   3. 调用 GPU::useProgram() 绑定到渲染管线
//
// 顶点属性布局（location）：
//   location=0 → position (vec4f) 顶点位置
//   location=1 → color    (vec4f) 顶点颜色
//   location=2 → uv       (vec2f) 纹理坐标
// ============================================================================

class DefaultShader:public Shader {
public:
	DefaultShader();
	~DefaultShader();

	// 顶点着色器 — 对单个顶点执行 MVP 变换
	// @param bindingMap  VAO 中的顶点属性描述符映射 (location → BindingDescription)
	// @param bufferMap   已绑定的 VBO 映射 (vboId → BufferObject*)
	// @param index       当前顶点的索引（第几个顶点）
	// @return VsOutput   裁剪空间坐标 + 顶点颜色 + 纹理坐标
	VsOutput vertexShader(
		const std::map<uint32_t, BindingDescription>& bindingMap,
		const std::map<uint32_t, BufferObject*>& bufferMap,
		const uint32_t& index
	) override;

	// 片段着色器 — 将插值后的顶点数据转为最终像素颜色
	// @param input  光栅化器重心插值后的逐片元 VsOutput
	// @param output 写入帧缓冲的最终像素数据（像素坐标、深度、RGBA 颜色）
	void fragmentShader(const VsOutput& input, FsOutput& output) override;

public:
	// === MVP 变换矩阵（列主序，与 OpenGL 约定一致） ===
	math::mat4f mModelMatrix;       // 模型矩阵：模型空间 → 世界空间
	math::mat4f mViewMatrix;        // 视图矩阵：世界空间 → 观察空间
	math::mat4f mProjectionMatrix;  // 投影矩阵：观察空间 → 裁剪空间
};