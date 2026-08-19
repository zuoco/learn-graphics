#pragma once
#include "../global/base.h"
#include "frameBuffer.h"
#include "../application/application.h"
#include "../math/math.h"
#include "dataStructures.h"
#include "bufferObject.h"
#include "vao.h"
#include "shader.h"

#define sgl GPU::getInstance()

class GPU {
public:
	static GPU* getInstance();
	GPU();

	~GPU();

	void initSurface(const uint32_t& width, const uint32_t& height, void* buffer = nullptr);

	void clear();

	void printVAO(const uint32_t& vaoID);

	uint32_t genBuffer();
	void deleteBuffer(const uint32_t& bufferID);
	void bindBuffer(const uint32_t& bufferType, const uint32_t& bufferID);
	void bufferData(const uint32_t& bufferType, size_t dataSize, void* data);

	uint32_t genVertexArray();
	void deleteVertexArray(const uint32_t& vaoID);
	void bindVertexArray(const uint32_t& vaoID);
	void vertexAttributePointer(
		const uint32_t& binding,
		const uint32_t& itemSize,
		const uint32_t& stride,
		const uint32_t& offset);

	void useProgram(Shader* shader);


	// 渲染管线总入口（模仿 OpenGL ES 的 glDrawElements）：
	// 一次调用完成 顶点着色 → 视锥裁剪 → 透视除法 → 屏幕映射 → 光栅化 → 透视恢复 → 片段着色，并写入帧缓冲。
	// @param drawMode 图元类型（如 DRAW_TRIANGLES），决定裁剪与光栅化时的拓扑
	// @param first    EBO 起始索引偏移，按元素个数计（非字节偏移），对应 glDrawElements 的 indices + first
	// @param count    本次要处理的索引个数，即处理 EBO 的 [first, first + count) 区间
	void drawElement(const uint32_t& drawMode, const uint32_t& first, const uint32_t& count);

	FrameBuffer* getFrameBuffer() const { return mFrameBuffer; }

private:
	// 顶点着色阶段：按 EBO 索引逐顶点调用 Shader::vertexShader，产出裁剪坐标 + 颜色 + UV。
	// 注意是按索引循环（非按顶点去重），共享顶点被多个三角形引用时会重复执行着色器。
	// @param vsOutputs 输出：着色后的 VsOutput 列表（调用方传入的空 vector，函数内 push_back）
	// @param vao       当前 VAO，描述顶点属性布局（binding → VBO/stride/offset）
	// @param ebo       当前 EBO，存储 uint32_t 类型索引数据
	// @param first     EBO 起始索引偏移，按元素个数计（非字节）
	// @param count     本次处理的索引个数，即 [first, first + count) 区间
	void vertexShaderStage(
		std::vector<VsOutput>& vsOutputs,
		const VertexArrayObject* vao,
		const BufferObject* ebo,
		const uint32_t first,
		const uint32_t count);

	void perspectiveDivision(VsOutput& vsOutput);
	void perspectiveRecover(VsOutput& vsOutput);
	void screenMapping(VsOutput& vsOutput);

	void trim(VsOutput& vsOutput);

private:
	static GPU* mInstance;
	FrameBuffer* mFrameBuffer{ nullptr };


	uint32_t mCurrentVBO{ 0 };
	uint32_t mCurrentEBO{ 0 };
	uint32_t mBufferCounter{ 0 };
	std::map<uint32_t, BufferObject*> mBufferMap;


	uint32_t mCurrentVAO{ 0 };
	uint32_t mVaoCounter{ 0 };
	std::map<uint32_t, VertexArrayObject*> mVaoMap;

	Shader* mShader{ nullptr };
	math::mat4f mScreenMatrix;
};
