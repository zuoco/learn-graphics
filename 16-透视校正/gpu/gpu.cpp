#include "gpu.h"
#include "raster.h"
#include "clipper.h"

GPU* GPU::mInstance = nullptr;
// 单例访问：返回全局唯一的 GPU 实例（首次调用时创建）
GPU* GPU::getInstance() {
	if (!mInstance) {
		mInstance = new GPU();
	}

	return mInstance;
}

GPU::GPU() {}

// 析构：释放帧缓冲以及所有 VBO / VAO 对象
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

// 初始化渲染表面：创建帧缓冲，并预计算 NDC → 屏幕像素的映射矩阵（mScreenMatrix）
void GPU::initSurface(const uint32_t& width, const uint32_t& height, void* buffer) {
	mFrameBuffer = new FrameBuffer(width, height, buffer);
	mScreenMatrix = math::screenMatrix<float>(width - 1, height - 1);
}

// 清屏：把颜色缓冲区全部填充为黑色 RGBA(0,0,0,0)，防止上一帧残留
void GPU::clear() {
	size_t pixelSize = mFrameBuffer->mWidth * mFrameBuffer->mHeight;
	std::fill_n(mFrameBuffer->mColorBuffer, pixelSize, RGBA(0, 0, 0, 0));
}

// 调试用：打印指定 VAO 的属性绑定信息
void GPU::printVAO(const uint32_t& vaoID) {
	auto iter = mVaoMap.find(vaoID);
	if (iter != mVaoMap.end()) {
		iter->second->print();
	}
}

// 生成一块缓冲区对象（VBO / EBO 通用），返回其 id
uint32_t GPU::genBuffer() {
	mBufferCounter++;
	mBufferMap.insert(std::make_pair(mBufferCounter, new BufferObject()));

	return mBufferCounter;
}

// 删除缓冲区对象并释放其内存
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

// 绑定缓冲区：设置当前 VBO 或 EBO（模拟 OpenGL 状态机，只记 id）
void GPU::bindBuffer(const uint32_t& bufferType, const uint32_t& bufferID) {
	if (bufferType == ARRAY_BUFFER) {
		mCurrentVBO = bufferID;
	}
	else if (bufferType == ELEMENT_ARRAY_BUFFER) {
		mCurrentEBO = bufferID;
	}
}

// 向当前绑定的缓冲区上传数据（数据会拷贝进 BufferObject）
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

// 生成一个顶点数组对象（VAO），返回其 id
uint32_t GPU::genVertexArray() {
	mVaoCounter++;
	mVaoMap.insert(std::make_pair(mVaoCounter, new VertexArrayObject()));

	return mVaoCounter;
}

// 删除 VAO 并释放其内存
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

// 绑定 VAO：设置为当前顶点数组对象
void GPU::bindVertexArray(const uint32_t& vaoID) {
	mCurrentVAO = vaoID;
}

// 设置当前 VAO 中某个 attribute 的读取方式（对应 OpenGL 的 glVertexAttribPointer）
// binding：属性位置（0 = 位置，1 = 颜色，2 = UV）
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

// 激活着色器：后续 drawElement 将使用该着色器的 vertexShader / fragmentShader
void GPU::useProgram(Shader* shader) {
	mShader = shader;
}

// 绘制入口（渲染管线总调度）：
// 顶点着色 → 视锥裁剪 → 透视除法 → 屏幕映射 → 光栅化 → 透视恢复 → 片段着色 → 写帧缓冲
void GPU::drawElement(const uint32_t& drawMode, const uint32_t& first, const uint32_t& count) {
	if (mCurrentVAO == 0 || mShader == nullptr || count == 0) {
		return;
	}

	// 把 VAO 拿出来备用
	auto vaoIter = mVaoMap.find(mCurrentVAO);
	if (vaoIter == mVaoMap.end()) {
		std::cerr << "Error: current vao is invalid!" << std::endl;
		return;
	}
	const VertexArrayObject* vao = vaoIter->second;
	auto bindingMap = vao->getBindingMap();

	// 把 ebo 拿出来
	auto eboIter = mBufferMap.find(mCurrentEBO);
	if (eboIter == mBufferMap.end()) {
		std::cerr << "Error: current ebo is invalid!" << std::endl;
		return;
	}
	const BufferObject* ebo = eboIter->second;

	// 顶点着色器计算：输出顶点在视椎体坐标系中的齐次坐标，以及顶点的 uv 和 颜色
	// 这些顶点可能位于视椎体内部，也可能位于外部，所以下一步要裁剪。
	std::vector<VsOutput> vsOutputs{};
	vertexShaderStage(vsOutputs, vao, ebo, first, count);

	if (vsOutputs.empty()) return;

	std::vector<VsOutput> clipOutputs{};
	// 裁剪：将位于视椎体外部的顶点剔除
	Clipper::doClipSpace(drawMode, vsOutputs, clipOutputs);
	if (clipOutputs.empty()) return;

	vsOutputs.clear();

	// 透视除法（Perspective Division）：
	// 计算 mOneOverW = 1/w，并将裁剪空间坐标 xyz 除以 w 变为 NDC；
	// 同时把颜色、UV 乘以 1/w，为后面的透视校正插值做准备
	for (auto& output : clipOutputs) {
		perspectiveDivision(output);
	}

	// 屏幕映射（Screen Mapping）：
	// 将 NDC 坐标 [-1,1] 映射到屏幕像素坐标 [0, width-1]、[0, height-1]
	for (auto& output : clipOutputs) {
		screenMapping(output);
	}

	// 光栅化（Rasterization）：
	// 对三角形做包围盒扫描，逐像素用重心坐标插值 1/w、深度、颜色、UV
	std::vector<VsOutput> rasterOutputs;
	Raster::rasterize(rasterOutputs, drawMode, clipOutputs);

	if (rasterOutputs.empty()) return;

	// 透视恢复（Perspective Recover）：
	// 将插值后的颜色、UV 除以插值得到的 1/w，恢复出透视校正后的真实属性值
	for (auto& output : rasterOutputs) {
		perspectiveRecover(output);
	}

	// 片段着色阶段（Fragment Shader）：
	// 对光栅化输出的每个片段调用 fragmentShader，得到最终颜色与像素位置
	FsOutput fsOutput;
	uint32_t pixelPos = 0;
	for (uint32_t i = 0; i < rasterOutputs.size(); ++i) {
		mShader->fragmentShader(rasterOutputs[i], fsOutput);

		// 二维像素坐标 (x, y) → 一维数组下标（行优先：y × 宽度 + x）
		pixelPos = fsOutput.mPixelPos.y * mFrameBuffer->mWidth + fsOutput.mPixelPos.x;
		// 把片段颜色写入帧缓冲的颜色缓冲区
		mFrameBuffer->mColorBuffer[pixelPos] = fsOutput.mColor;
	}
}

// 顶点着色阶段：按 EBO 索引逐个取顶点，调用 Shader::vertexShader 生成 VsOutput
void GPU::vertexShaderStage(
	std::vector<VsOutput>& vsOutputs,
	const VertexArrayObject* vao,
	const BufferObject* ebo,
	const uint32_t first,
	const uint32_t count)
{
	// 取出 VAO
	auto bindingMap = vao->getBindingMap();
    // 取出 EBO
	byte* indicesData = ebo->getBuffer();

	uint32_t index = 0;
	for (uint32_t i = first; i < first + count; ++i)
	{
		size_t indicesOffset = i * sizeof(uint32_t);
		// 将当前索引值拷贝到 index 中的
		// 每个索引是 sizeof(uint32_t) 字节
		memcpy(&index, indicesData + indicesOffset, sizeof(uint32_t));

		// 顶点着色器：输出顶点在裁剪空间（Clip Space）的齐次坐标。，以及顶点的 uv 和 颜色
		VsOutput output = mShader->vertexShader(bindingMap, mBufferMap, index);

		// 放到输出缓存中
		vsOutputs.push_back(output);
	}
}

// 透视除法（Perspective Division）：
// 计算 mOneOverW = 1/w，裁剪空间坐标 xyz 除以 w 变为 NDC（w 置 1），
// 颜色/UV 乘以 1/w 为透视校正插值做准备，最后用 trim 钳制到 [-1,1]
void GPU::perspectiveDivision(VsOutput& vsOutput) {
	vsOutput.mOneOverW = 1.0f / vsOutput.mPosition.w;

	// 这一步可以理解为归一化，所有可见点落入 `[-1,1]³` 标准立方体。
	// x，y 大于 w 的点位于视椎体尾部，已经被裁剪掉了。
	vsOutput.mPosition *= vsOutput.mOneOverW;

	// w 表示深度信息，w = -z_view，
	// 透视除法后，信息已用完，无保留价值,
	// NDC 点的标准形态就是 w=1；下游仿射操作的前提。
	vsOutput.mPosition.w = 1.0f;

	vsOutput.mColor *= vsOutput.mOneOverW;
	vsOutput.mUV *= vsOutput.mOneOverW;

	// 将顶点坐标归一化到 [-1, 1]
	trim(vsOutput);
}

// 透视恢复（Perspective Recover）：
// 光栅化插值完成后，把颜色/UV 除以插值得到的 1/w，还原透视校正后的真实属性值
void GPU::perspectiveRecover(VsOutput& vsOutput) {
	vsOutput.mColor /= vsOutput.mOneOverW;
	vsOutput.mUV /= vsOutput.mOneOverW;
}

// 屏幕映射（Screen Mapping）：把 NDC 坐标 [-1,1] 变换为屏幕像素坐标
void GPU::screenMapping(VsOutput& vsOutput) {
	vsOutput.mPosition = mScreenMatrix * vsOutput.mPosition;
}

// 修剪（Trim）： 把透视除法后的 NDC 坐标 x/y/z 钳制到 [-1, 1] 范围内
// 用途：浮点舍入可能让 xyz/w 的结果略微越界（如 1.0000001），
//       若不修正，屏幕映射后像素坐标会超出 [0, width-1]，导致帧缓冲越界写
// 注意：这是数值保险，不能替代裁剪（真正的视锥裁剪在透视除法前已完成）
void GPU::trim(VsOutput& vsOutput) {

	// 钳制 x 分量
	if (vsOutput.mPosition.x < -1.0f) {
		vsOutput.mPosition.x = -1.0f;
	}

	if (vsOutput.mPosition.x > 1.0f) {
		vsOutput.mPosition.x = 1.0f;
	}

	// 钳制 y 分量
	if (vsOutput.mPosition.y < -1.0f) {
		vsOutput.mPosition.y = -1.0f;
	}

	if (vsOutput.mPosition.y > 1.0f) {
		vsOutput.mPosition.y = 1.0f;
	}

	// 钳制 z 分量（深度）
	if (vsOutput.mPosition.z < -1.0f) {
		vsOutput.mPosition.z = -1.0f;
	}

	if (vsOutput.mPosition.z > 1.0f) {
		vsOutput.mPosition.z = 1.0f;
	}
}
