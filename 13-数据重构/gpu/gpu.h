#pragma once
#include "../global/base.h"
#include "frameBuffer.h"

#include "../math/math.h"
#include "dataStructures.h"
#include "bufferObject.h"
#include "vao.h"

// 全局单例访问宏，等价于 GPU::getInstance()
#define sgl GPU::getInstance()

// GPU 单例，管理软件渲染状态机。
// 提供 OpenGL 风格的缓冲对象（VBO/EBO）、顶点数组对象（VAO）和帧缓冲操作接口。
class GPU {
public:
	// 返回单例实例（首次调用时创建）
	static GPU* getInstance();
	GPU();
	~GPU();

	// 绑定外部帧缓冲（来自 Application 的画布内存）
	void initSurface(const uint32_t& width, const uint32_t& height, void* buffer = nullptr);

	// 清空帧缓冲为背景色
	void clear();

	// 打印指定 VAO 的绑定状态到 stdout（用于调试）
	void printVAO(const uint32_t& vaoID);

	// --- 缓冲对象 API（VBO / EBO）---

	// 生成一个新的缓冲句柄并返回其 ID
	uint32_t genBuffer();
	// 删除缓冲并释放其在 GPU 端的内存
	void deleteBuffer(const uint32_t& bufferID);
	// 将缓冲绑定为当前目标（ARRAY_BUFFER 或 ELEMENT_ARRAY_BUFFER）
	void bindBuffer(const uint32_t& bufferType, const uint32_t& bufferID);
	// 向当前绑定的指定类型缓冲上传数据
	void bufferData(const uint32_t& bufferType, size_t dataSize, void* data);

	// --- 顶点数组对象 API（VAO）---

	// 生成一个新的 VAO 句柄并返回其 ID
	uint32_t genVertexArray();
	// 删除 VAO 并释放其状态
	void deleteVertexArray(const uint32_t& vaoID);
	// 绑定 VAO——后续的 vertexAttributePointer 调用将记录到此 VAO 中
	void bindVertexArray(const uint32_t& vaoID);

	
	// 描述如何从当前绑定的 ARRAY_BUFFER 中读取顶点属性：
	//   binding  - 属性位置（类似 glVertexAttribPointer 的 index 参数）
	//   itemSize - 每个顶点的分量数（1、2、3 或 4）
	//   stride   - 连续顶点之间的字节偏移
	//   offset   - 缓冲中第一个分量的字节偏移
	void vertexAttributePointer(
		const uint32_t& binding,
		const uint32_t& itemSize,
		const uint32_t& stride,
		const uint32_t& offset);

private:
	static GPU* mInstance;                  // 单例实例

	FrameBuffer* mFrameBuffer{ nullptr };   // 像素缓冲（外部内存，由 Application 持有）

	// 缓冲对象状态
	uint32_t mCurrentVBO{ 0 };              // 当前绑定的 ARRAY_BUFFER 句柄
	uint32_t mCurrentEBO{ 0 };              // 当前绑定的 ELEMENT_ARRAY_BUFFER 句柄
	uint32_t mBufferCounter{ 0 };           // 单调递增的句柄分配计数器
	std::map<uint32_t, BufferObject*> mBufferMap; // 句柄 → 缓冲存储

	// VAO 状态
	uint32_t mCurrentVAO{ 0 };              // 当前绑定的 VAO 句柄
	uint32_t mVaoCounter{ 0 };              // 单调递增的句柄分配计数器

	// <VAO-ID, <VBO-ID, VAO-OBJ>>
	std::map<uint32_t, VertexArrayObject*> mVaoMap; 
};