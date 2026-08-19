#pragma once
#include "../global/base.h"
#include "frameBuffer.h"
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

	// 开启指定管线能力（模仿 OpenGL 的 glEnable 状态机接口）
	void enable(const uint32_t& value);

	void disable(const uint32_t& value);

	// 定义那一面是三角形的正面
	void frontFace(const uint32_t& value);

	// 启用面剔除的情况下剔除哪一面
	void cullFace(const uint32_t& value);

	void depthFunc(const uint32_t& depthFunc);

	void drawElement(const uint32_t& drawMode, const uint32_t& first, const uint32_t& count);

	FrameBuffer* getFrameBuffer() const { return mFrameBuffer; }

private:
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

	bool depthTest(const FsOutput& output);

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

	bool mEnableCullFace{ true };
	uint32_t mFrontFace{ FRONT_FACE_CCW };
	uint32_t mCullFace{ BACK_FACE };

	bool mEnableDepthTest{ true };      // 是否启用深度测试
	uint32_t mDepthFunc{ DEPTH_LESS };  // 深度比较规则，新深度大于旧深度，还是新深度小于旧深度
};
