#include "gpu.h"
#include "raster.h"
#include "clipper.h"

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

void GPU::initSurface(const uint32_t& width, const uint32_t& height, void* buffer) {
	mFrameBuffer = new FrameBuffer(width, height, buffer);
	mScreenMatrix = math::screenMatrix<float>(width - 1, height - 1);
}

void GPU::clear() {
	size_t pixelSize = mFrameBuffer->mWidth * mFrameBuffer->mHeight;
	std::fill_n(mFrameBuffer->mColorBuffer, pixelSize, RGBA(0, 0, 0, 0));
	std::fill_n(mFrameBuffer->mDepthBuffer, pixelSize, 1.0f);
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

void GPU::enable(const uint32_t& value) {
	// 开启指定管线能力（模仿 OpenGL 的 glEnable 状态机接口）
	switch (value)
	{
	case CULL_FACE:		// 背面剔除：光栅化前丢弃背面三角形
		mEnableCullFace = true;
		break;
	case DEPTH_TEST:	// 深度测试：写颜色前用深度缓冲决定片段去留
		mEnableDepthTest = true;
		break;
	default:			// 未定义的能力编号：忽略
		break;
	}
}

void GPU::disable(const uint32_t& value) {
	switch (value)
	{
	case CULL_FACE:
		mEnableCullFace = false;
		break;
	case DEPTH_TEST:
		mEnableDepthTest = false;
		break;
	default:
		break;
	}
}

void GPU::frontFace(const uint32_t& value) {
	// 定义三角形正面绕序：FRONT_FACE_CW（顺时针）或 FRONT_FACE_CCW（逆时针）
	mFrontFace = value;
}

void GPU::cullFace(const uint32_t& value) {
	// 指定剔除哪一面：FRONT_FACE（剔除正面）或 BACK_FACE（剔除背面）
	mCullFace = value;
}

void GPU::depthFunc(const uint32_t& depthFunc) {
	// 设置深度比较函数：DEPTH_LESS（新z<旧z 通过）或 DEPTH_GREATER（新z>旧z 通过）
	mDepthFunc = depthFunc;
}

void GPU::drawElement(const uint32_t& drawMode, const uint32_t& first, const uint32_t& count) {
	if (mCurrentVAO == 0 || mShader == nullptr || count == 0) {
		return;
	}

	auto vaoIter = mVaoMap.find(mCurrentVAO);
	if (vaoIter == mVaoMap.end()) {
		std::cerr << "Error: current vao is invalid!" << std::endl;
		return;
	}

	const VertexArrayObject* vao = vaoIter->second;
	auto bindingMap = vao->getBindingMap();

	auto eboIter = mBufferMap.find(mCurrentEBO);
	if (eboIter == mBufferMap.end()) {
		std::cerr << "Error: current ebo is invalid!" << std::endl;
		return;
	}

	const BufferObject* ebo = eboIter->second;

	std::vector<VsOutput> vsOutputs{};
	vertexShaderStage(vsOutputs, vao, ebo, first, count);

	if (vsOutputs.empty()) return;

	std::vector<VsOutput> clipOutputs{};
	Clipper::doClipSpace(drawMode, vsOutputs, clipOutputs);
	if (clipOutputs.empty()) return;

	vsOutputs.clear();

	for (auto& output : clipOutputs) {
		perspectiveDivision(output);
	}

	std::vector<VsOutput> cullOutputs = clipOutputs;
	if (drawMode == DRAW_TRIANGLES && mEnableCullFace) {
		cullOutputs.clear();
		for (uint32_t i = 0; i < clipOutputs.size() - 2; i += 3) {
			if (Clipper::cullFace(mFrontFace, mCullFace, clipOutputs[i], clipOutputs[i + 1], clipOutputs[i + 2])) {
				auto start = clipOutputs.begin() + i;
				auto end = clipOutputs.begin() + i + 3;
				cullOutputs.insert(cullOutputs.end(), start, end);
			}
		}
	}

	for (auto& output : cullOutputs) {
		screenMapping(output);
	}

	std::vector<VsOutput> rasterOutputs;
	Raster::rasterize(rasterOutputs, drawMode, cullOutputs);

	if (rasterOutputs.empty()) return;

	for (auto& output : rasterOutputs) {
		perspectiveRecover(output);
	}

	// 片段着色 & 深度测试：fsOutput 声明在循环外以复用，避免每个片段重新构造
	FsOutput fsOutput;
	uint32_t pixelPos = 0;
	for (uint32_t i = 0; i < rasterOutputs.size(); ++i) {
		// 1. 执行片段着色器（无早退——shader 始终运行，深度测试在其后）
		mShader->fragmentShader(rasterOutputs[i], fsOutput);
		// 2. 计算屏幕空间像素索引（行优先：y * 宽度 + x）
		pixelPos = fsOutput.mPixelPos.y * mFrameBuffer->mWidth + fsOutput.mPixelPos.x;

		// 3. 深度测试：通过时 depthTest() 内部同步更新深度缓冲；失败则跳过写色
		if (mEnableDepthTest && !depthTest(fsOutput)) {
			continue;
		}

		// 4. 深度测试通过（或未开启）→ 写入颜色缓冲
		mFrameBuffer->mColorBuffer[pixelPos] = fsOutput.mColor;
	}
}

void GPU::vertexShaderStage(
	std::vector<VsOutput>& vsOutputs,
	const VertexArrayObject* vao,
	const BufferObject* ebo,
	const uint32_t first,
	const uint32_t count) {
	auto bindingMap = vao->getBindingMap();
	byte* indicesData = ebo->getBuffer();

	uint32_t index = 0;
	for (uint32_t i = first; i < first + count; ++i) {

		size_t indicesOffset = i * sizeof(uint32_t);
		memcpy(&index, indicesData + indicesOffset, sizeof(uint32_t));

		VsOutput output = mShader->vertexShader(bindingMap, mBufferMap, index);
		vsOutputs.push_back(output);
	}
}

void GPU::perspectiveDivision(VsOutput& vsOutput) {
	vsOutput.mOneOverW = 1.0f / vsOutput.mPosition.w;

	vsOutput.mPosition *= vsOutput.mOneOverW;
	vsOutput.mPosition.w = 1.0f;

	vsOutput.mColor *= vsOutput.mOneOverW;
	vsOutput.mUV *= vsOutput.mOneOverW;

	trim(vsOutput);
}

void GPU::perspectiveRecover(VsOutput& vsOutput) {
	vsOutput.mColor /= vsOutput.mOneOverW;
	vsOutput.mUV /= vsOutput.mOneOverW;
}

void GPU::screenMapping(VsOutput& vsOutput) {
	vsOutput.mPosition = mScreenMatrix * vsOutput.mPosition;
}

void GPU::trim(VsOutput& vsOutput) {

	if (vsOutput.mPosition.x < -1.0f) {
		vsOutput.mPosition.x = -1.0f;
	}

	if (vsOutput.mPosition.x > 1.0f) {
		vsOutput.mPosition.x = 1.0f;
	}

	if (vsOutput.mPosition.y < -1.0f) {
		vsOutput.mPosition.y = -1.0f;
	}

	if (vsOutput.mPosition.y > 1.0f) {
		vsOutput.mPosition.y = 1.0f;
	}

	if (vsOutput.mPosition.z < -1.0f) {
		vsOutput.mPosition.z = -1.0f;
	}

	if (vsOutput.mPosition.z > 1.0f) {
		vsOutput.mPosition.z = 1.0f;
	}
}

// 深度测试：比较当前片段的屏幕空间深度与深度缓冲中的值
// 比较的是屏幕空间 z（由 DefaultShader::fragmentShader 中 output.mDepth = input.mPosition.z 设定）
// 返回 true 表示测试通过（保留片段），false 表示失败（丢弃片段）
// 注意：深度缓冲仅在测试通过时更新（避免失败片段污染深度值）
bool GPU::depthTest(const FsOutput& output) {
	// 计算像素在线性缓冲中的索引（行优先：y * 宽度 + x）
	uint32_t pixelPos = output.mPixelPos.y * mFrameBuffer->mWidth + output.mPixelPos.x;
	// 读取该像素当前存储的深度值
	float oldDepth = mFrameBuffer->mDepthBuffer[pixelPos];
	// 根据当前深度函数（mDepthFunc）决定通过条件
	switch (mDepthFunc)
	{
	case DEPTH_LESS:
		// DEPTH_LESS：新片段深度 < 已有深度时通过（默认模式，近处物体遮挡远处）
		if (output.mDepth < oldDepth) {
			mFrameBuffer->mDepthBuffer[pixelPos] = output.mDepth;  // 通过→更新深度缓冲
			return true;
		}
		else {
			return false;  // 失败→丢弃片段
		}
		break;
	case DEPTH_GREATER:
		// DEPTH_GREATER：新片段深度 > 已有深度时通过（用于特殊效果，如绘制远处物体）
		if (output.mDepth > oldDepth) {
			mFrameBuffer->mDepthBuffer[pixelPos] = output.mDepth;  // 通过→更新深度缓冲
			return true;
		}
		else {
			return false;  // 失败→丢弃片段
		}
		break;
	default:
		// 未知深度函数→保守丢弃
		return false;
		break;
	}

}
