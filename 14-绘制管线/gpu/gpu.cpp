#include "gpu.h"
#include "raster.h"

GPU* GPU::mInstance = nullptr;
GPU* GPU::getInstance() {
	if (!mInstance) {
		mInstance = new GPU();
	}

	return mInstance;
}

GPU::GPU() {}

GPU::~GPU() {
	if (mFrameBuffer) {
		delete mFrameBuffer;
	}

	for (auto iter : mBufferMap) {
		delete iter.second;
	}
	mBufferMap.clear();

	for (auto iter : mVaoMap) {
		delete iter.second;
	}
	mVaoMap.clear();
}

void GPU::initSurface(const uint32_t& width, const uint32_t& height) {
	mFrameBuffer = new FrameBuffer(width, height);
	mScreenMatrix = math::screenMatrix<float>(width - 1, height - 1);
}

void GPU::clear() {
	size_t pixelSize = mFrameBuffer->mWidth * mFrameBuffer->mHeight;
	std::fill_n(mFrameBuffer->mColorBuffer, pixelSize, RGBA(0, 0, 0, 0));
}

void GPU::printVAO(const uint32_t& vaoID) {
	auto iter = mVaoMap.find(vaoID);
	if (iter != mVaoMap.end()) {
		iter->second->print();
	}
}

uint32_t GPU::genBuffer() {
	mBufferCounter++;
	mBufferMap.insert(std::make_pair(mBufferCounter, new BufferObject()));

	return mBufferCounter;
}

void GPU::deleteBuffer(const uint32_t& bufferID) {
	auto iter = mBufferMap.find(bufferID);
	if (iter != mBufferMap.end()) {
		delete iter->second;
	}
	else {
		return;
	}

	mBufferMap.erase(iter);
}

void GPU::bindBuffer(const uint32_t& bufferType, const uint32_t& bufferID) {
	if (bufferType == ARRAY_BUFFER) {
		mCurrentVBO = bufferID;
	}
	else if (bufferType == ELEMENT_ARRAY_BUFFER) {
		mCurrentEBO = bufferID;
	}
}

void GPU::bufferData(const uint32_t& bufferType, size_t dataSize, void* data) {
	uint32_t bufferID = 0;
	if (bufferType == ARRAY_BUFFER) {
		bufferID = mCurrentVBO;
	}
	else if (bufferType == ELEMENT_ARRAY_BUFFER) {
		bufferID = mCurrentEBO;
	}
	else {
		assert(false);
	}

	auto iter = mBufferMap.find(bufferID);
	if (iter == mBufferMap.end()) {
		assert(false);
	}

	BufferObject* bufferObject = iter->second;
	bufferObject->setBufferData(dataSize, data);
}

uint32_t GPU::genVertexArray() {
	mVaoCounter++;
	mVaoMap.insert(std::make_pair(mVaoCounter, new VertexArrayObject()));

	return mVaoCounter;
}

void GPU::deleteVertexArray(const uint32_t& vaoID) {
	auto iter = mVaoMap.find(vaoID);
	if (iter != mVaoMap.end()) {
		delete iter->second;
	}
	else {
		return;
	}

	mVaoMap.erase(iter);
}

void GPU::bindVertexArray(const uint32_t& vaoID) {
	mCurrentVAO = vaoID;
}

void GPU::vertexAttributePointer(
	const uint32_t& binding,
	const uint32_t& itemSize,
	const uint32_t& stride,
	const uint32_t& offset)
{
	auto iter = mVaoMap.find(mCurrentVAO);
	if (iter == mVaoMap.end()) {
		assert(false);
	}

	auto vao = iter->second;
	vao->set(binding, mCurrentVBO, itemSize, stride, offset);
}

void GPU::useProgram(Shader* shader) {
	mShader = shader;
}

void GPU::drawElement(const uint32_t& drawMode, const uint32_t& first, const uint32_t& count) {
	if (mCurrentVAO == 0 || mShader == nullptr || count == 0) {
		return;
	}

	//1 get vao
	auto vaoIter = mVaoMap.find(mCurrentVAO);
	if (vaoIter == mVaoMap.end()) {
		std::cerr << "Error: current vao is invalid!" << std::endl;
		return;
	}

	const VertexArrayObject* vao = vaoIter->second;
	auto bindingMap = vao->getBindingMap();

	//2 get ebo
	auto eboIter = mBufferMap.find(mCurrentEBO);
	if (eboIter == mBufferMap.end()) {
		std::cerr << "Error: current ebo is invalid!" << std::endl;
		return;
	}

	const BufferObject* ebo = eboIter->second;

	/*
	* VertexShader 处理阶段
	* 作用：
	*	根据当前Ebo的index顺序读取顶点，并逐一通过vsShader，
		得到裁剪空间的顶点输出vsOutputs
	*/
	std::vector<VsOutput> vsOutputs{};
	vertexShaderStage(vsOutputs, vao, ebo, first, count);

	if (vsOutputs.empty()) return;

	
	// NDC转换阶段：将顶点转换到NDC下
	for (auto& output : vsOutputs) {
		perspectiveDivision(output); // 原地修改数据
	}

	// 屏幕映射处理阶段，将NDC下的点，通过screenMatrix，转换到屏幕空间
	for (auto& output : vsOutputs) {
		screenMapping(output);  // 原地修改数据
	}

	// 光栅化处理阶段：将散点光栅化为需要的 Fragment	
	std::vector<VsOutput> rasterOutputs;
	// 传入的 drawMode 是 DRAW_TRIANGLES，也就是执行三角形光栅化
	Raster::rasterize(rasterOutputs, drawMode, vsOutputs);

	if (rasterOutputs.empty()) return;

	// 着色处理阶段，依次处理每个fragment
	FsOutput fsOutput;
	uint32_t pixelPos = 0;
	for (uint32_t i = 0; i < rasterOutputs.size(); ++i) {
		mShader->fragmentShader(rasterOutputs[i], fsOutput);
		pixelPos = fsOutput.mPixelPos.y * mFrameBuffer->mWidth + fsOutput.mPixelPos.x;
		mFrameBuffer->mColorBuffer[pixelPos] = fsOutput.mColor;
	}
}

// --------------------------------------------------------------------------
// vertexShaderStage — 顶点着色器阶段
// 管线位置：drawElement 的第一步，在透视除法和屏幕映射之前执行
//
// 功能：
//   按 EBO 中存储的索引顺序，逐一取出顶点索引 index，
//   对每个 index 调用当前绑定 Shader 的 vertexShader()，
//   将每次调用产出的 VsOutput（裁剪空间坐标 + 颜色 + UV）收集到 vsOutputs 数组。
//
// 输入：
//   @param vao       当前绑定的 VAO，提供 bindingMap（location → VBO 属性读取规则）
//   @param ebo       当前绑定的 EBO，提供原始索引字节数据
//   @param first     EBO 中起始索引的偏移量（从此位置开始读取）
//   @param count     总共处理的顶点数量
//
// 隐式输入（GPU 成员变量）：
//   mShader    — 当前绑定的 Shader，vertexShader() 内部按 bindingMap 从 mBufferMap 读取顶点属性
//   mBufferMap — VBO 全集（ID → BufferObject*），供 Shader::getVector() 按 VBO ID 查找原始顶点数据
//
// 输出：
//   @param[out] vsOutputs  顶点着色器输出数组，每元素包含裁剪空间坐标 mPosition + mColor + mUV
//                          后续依次经过 perspectiveDivision → screenMapping → 光栅化 → fragmentShader
// --------------------------------------------------------------------------
void GPU::vertexShaderStage(
	std::vector<VsOutput>& vsOutputs,
	const VertexArrayObject* vao,
	const BufferObject* ebo,
	const uint32_t first,
	const uint32_t count) {
	// 从 VAO 获取属性读取规则：各种 VBO 的读取方法
	auto bindingMap = vao->getBindingMap();
	// 从 EBO 获取定点索引
	byte* indicesData = ebo->getBuffer();

	uint32_t index = 0;
	// 遍历 EBO 中 [first, first+count) 范围的索引值
	for (uint32_t i = first; i < first + count; ++i) {
		// 按字节偏移量读取第 i 个索引值
		// 每个索引占 sizeof(uint32_t) = 4 字节
		size_t indicesOffset = i * sizeof(uint32_t);
		memcpy(&index, indicesData + indicesOffset, sizeof(uint32_t));

		// 调用着色器的顶点着色函数
		VsOutput output = mShader->vertexShader(bindingMap, mBufferMap, index);
		vsOutputs.push_back(output);
	}
}

void GPU::perspectiveDivision(VsOutput& vsOutput) {
	float oneOverW = 1.0f / vsOutput.mPosition.w;

	vsOutput.mPosition *= oneOverW;
	vsOutput.mPosition.w = 1.0f;
}

void GPU::screenMapping(VsOutput& vsOutput) {
	vsOutput.mPosition = mScreenMatrix * vsOutput.mPosition;
}
