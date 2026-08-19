#pragma once
#include "../global/base.h"
#include "frameBuffer.h"
#include "../math/math.h"
#include "dataStructures.h"
#include "bufferObject.h"
#include "vao.h"
#include "shader.h"
#include "texture.h"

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

	void enable(const uint32_t& value);
	void disable(const uint32_t& value);

	void frontFace(const uint32_t& value);
	void cullFace(const uint32_t& value);

	void depthFunc(const uint32_t& depthFunc);
	void depthWrite(bool value);

	uint32_t genTexture();
	void deleteTexture(const uint32_t& texID);
	void bindTexture(const uint32_t& texID);
	void texImage2D(const uint32_t& width, const uint32_t& height, void* data);
	void texParameter(const uint32_t& param, const uint32_t& value);

	// 用当前绑定的 VAO（顶点属性）和 EBO（索引缓冲），把 count 个索引从 first 开始逐条取出来，走完整个图形管线，把结果写进帧缓冲。
    // 	 - drawMode：图元类型，如 DRAW_TRIANGLES（每 3 个索引一个三角形）。
    //   - first：从 EBO 第几个索引开始，不是字节偏移。实现里用 first * sizeof(uint32_t) 计算偏移。
    //   - count：总共取多少个索引（不是顶点数、不是三角形数）。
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

	RGBA blend(const FsOutput& output);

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

	bool mEnableCullFace{ false };
	uint32_t mFrontFace{ FRONT_FACE_CCW };
	uint32_t mCullFace{ BACK_FACE };

	bool mEnableDepthTest{ true };
	bool mEnableDepthWrite{ true };
	uint32_t mDepthFunc{ DEPTH_LESS };

	bool mEnableBlending{ false };

	uint32_t mCurrentTexture{ 0 };
	uint32_t mTextureCounter{ 0 };
	std::map<uint32_t, Texture*> mTextureMap;
};