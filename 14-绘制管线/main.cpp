#include <iostream>
#include <chrono>
#include "slint.h"
#include "appwindow.h"
#include "application/application.h"
#include "gpu/gpu.h"
#include "gpu/dataStructures.h"
#include "gpu/shader/defaultShader.h"

// ============================================================================
// 全局变量 — 定义窗口尺寸、渲染资源 ID、着色器与变换矩阵
// 这些变量被 prepare() 初始化，由 render() 每帧驱动更新
// ============================================================================

// 窗口 / 帧缓冲尺寸（像素）
// 同时决定了 Slint 窗口大小和 GPU 内部 FrameBuffer 的宽高
uint32_t WIDTH = 800;
uint32_t HEIGHT = 600;

// === 顶点缓冲对象（VBO）ID ===
// 非交错布局（non-interleaved）：
//   每个 VBO 只存储一种顶点属性，
//   分别存放 position / color / uv 三类数据
uint32_t positionVbo = 0;  // 顶点位置 VBO（location=0, 每个顶点 3 个 float）
uint32_t colorVbo = 0;     // 顶点颜色 VBO（location=1, 每个顶点 4 个 float）
uint32_t uvVbo = 0;        // 纹理坐标 VBO（location=2, 每个顶点 2 个 float）

// === 索引缓冲对象（EBO）与顶点数组对象（VAO） ===
uint32_t ebo = 0;  // 索引缓冲 ID：定义三个顶点构成三角形的绘制顺序
uint32_t vao = 0;  // VAO ID：记录每个 VBO 的绑定关系与属性读取规则

// === 着色器 ===
// DefaultShader 实现 MVP 变换 + 颜色透传
// 生命周期：prepare() 中 new，main() 结束时 delete
DefaultShader* shader = nullptr;

// === MVP 变换矩阵（列主序，与 OpenGL 约定一致） ===
// 对应 DefaultShader 的同名成员变量，
// 每帧由 render() 拷贝到 shader 中以驱动顶点变换管线
math::mat4f modelMatrix;       // M：模型空间 → 世界空间（每帧通过 transform() 更新）
math::mat4f viewMatrix;        // V：世界空间 → 观察空间（构造时设置一次，后续不变）
math::mat4f perspectiveMatrix; // P：观察空间 → 裁剪空间（构造时设置一次，后续不变）

// 旋转动画的累积角度（弧度制）
// 每帧在 transform() 中递增 0.01 弧度，
// 用于构造绕 Y 轴的模型旋转矩阵，驱动三角形的旋转动画
float angle = 0.0f;

// --------------------------------------------------------------------------
// transform() — 每帧更新模型矩阵，驱动旋转动画
// 将 angle 递增后，构造一个绕世界 Y 轴旋转 angle 弧度的模型矩阵
// --------------------------------------------------------------------------
void transform() {
	angle += 0.01f;    // 每帧递增约 0.57°（约 60fps 时每秒旋转约 34°）

	// 模型变换：单位矩阵 → 绕 Y 轴旋转 angle 弧度
	// modelMatrix 将顶点从"模型空间"变换到"世界空间"
	modelMatrix = math::rotate(math::mat4f(1.0f), angle, math::vec3f{ 0.0f, 1.0f, 0.0f });
}

// ============================================================================
// render() — 每帧绘制管线
//
// 管线流程（对应 GPU::drawElement 内部执行顺序）：
//   1. 更新 MVP 矩阵（绑定到 Shader）
//   2. 清空帧缓冲（填充背景色）
//   3. 激活着色器程序
//   4. 绑定 VAO（获取顶点属性布局）
//   5. 绑定 EBO（获取索引数据）
//   6. 执行绘制 → Vertex Shader → 透视除法 → 屏幕映射 → 光栅化 → Fragment Shader
// ============================================================================
void render() {
	// ---- 1. 更新动画与 MVP 矩阵 ----
	transform();                               // 更新 modelMatrix（绕 Y 轴旋转）

	// 将全局 MVP 矩阵拷贝到 shader，驱动本轮绘制的顶点变换
	shader->mModelMatrix = modelMatrix;
	shader->mViewMatrix = viewMatrix;
	shader->mProjectionMatrix = perspectiveMatrix;

	// ---- 2. 执行 GPU 绘制管线 ----
	sgl->clear();                              // 清空帧缓冲（填充默认背景色黑色）

	// 绑定着色器到管线（后续 drawElement 会调用此 Shader 的 vertexShader / fragmentShader）
	sgl->useProgram(shader);

	// 绑定 VAO，获取顶点属性读取规则（location → VBOId 映射）
	sgl->bindVertexArray(vao);

	// 绑定 EBO，指定索引缓冲（drawElement 从中读取顶点索引序列）
	sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, ebo);

	// 执行绘制：三角形图元，从索引 0 开始，共 3 个顶点（1 个三角形）
	// 内部流程：Vertex Shader → Perspective Division → Screen Mapping → Rasterization → Fragment Shader
	sgl->drawElement(DRAW_TRIANGLES, 0, 3);
}

// ============================================================================
// prepare() — 初始化绘制管线
//
// 在渲染循环开始前执行一次，完成以下初始化工作：
//   1. 创建 DefaultShader 实例（MVP 变换 + 颜色透传着色器）
//   2. 设置相机矩阵（透视投影 + 视图变换）
//   3. 定义三角形顶点数据（position / color / uv / indices）
//   4. 创建 EBO（索引缓冲）并上传 indices 到 GPU
//   5. 创建 VAO 并绑定（顶点属性布局容器）
//   6. 创建 3 个 VBO（非交错布局）并上传顶点数据到 GPU
//
// 注意：vertexAttributePointer() 隐式读取当前绑定的 ARRAY_BUFFER
//       的 VBO ID（存储在 GPU::mCurrentVBO 中），
//       并将其记录为指定 location 的顶点属性来源。
//       这是硬件 OpenGL 的 glVertexAttribPointer 行为模拟。
// ============================================================================
void prepare() {
	// ---- 1. 创建着色器程序 ----
	// DefaultShader: 实现 MVP 变换（vertexShader） + 颜色透传（fragmentShader）
	shader = new DefaultShader();

	// ---- 2. 设置相机（投影矩阵 + 视图矩阵） ----

	// 透视投影矩阵：垂直 FOV=60°（角度制），宽高比=WIDTH/HEIGHT，
	// 近裁剪面=0.1，远裁剪面=100.0
	// 将观察空间中的点投影到裁剪空间（产生近大远小的透视效果）
	perspectiveMatrix = math::perspective(60.0f, (float)WIDTH / (float)HEIGHT, 0.1f, 100.0f);

	// 视图矩阵：将世界坐标中的物体变换到相机空间
	auto cameraModelMatrix = math::translate(math::mat4f(1.0f), math::vec3f{ 0.0f, 0.0f, 3.0f });
	viewMatrix = math::inverse(cameraModelMatrix);

	// ---- 3. 顶点数据定义 ----
	// 三角形的三个顶点，每个顶点包含三种属性（非交错存储）

	// 位置数据（location=0）：三角形在模型空间中的坐标 (x, y, z)
	// 顶点 0: 左下角  (-0.5, -0.5, 0.0)
	// 顶点 1: 左上角  (-0.5,  0.5, 0.0)
	// 顶点 2: 右下角  ( 0.5, -0.5, 0.0)
	float positions[] = {
		-0.5f, -0.5f, 0.0f,
		-0.5f,  0.5f, 0.0f,
		 0.5f, -0.5f, 0.0f,
	};

	// 颜色数据（location=1）：每个顶点的 RGBA 颜色（浮点 [0,1]）
	float colors[] = {
		1.0f, 0.0f, 0.0f, 1.0f,   // 顶点 0: 红色
		0.0f, 1.0f, 0.0f, 1.0f,   // 顶点 1: 绿色
		0.0f, 0.0f, 1.0f, 1.0f,   // 顶点 2: 蓝色
	};

	// 纹理坐标（location=2）：当前未在 DefaultShader 中使用，但已完成绑定
	// 预留用于后续纹理采样章节
	float uvs[] = {
		0.0f, 0.0f,   // 顶点 0: 纹理左下角
		0.0f, 1.0f,   // 顶点 1: 纹理左上角
		1.0f, 0.0f,   // 顶点 2: 纹理右下角
	};

	// 索引数据：按顺序 {0, 1, 2} 连接三个顶点构成一个三角形
	// 索引 0 → 顶点 0 (左下), 
	// 索引 1 → 顶点 1 (左上), 
	// 索引 2 → 顶点 2 (右下)
	uint32_t indices[] = { 0, 1, 2 };

	// =====================================================================
	// 4. 创建 EBO（索引缓冲对象）
	//
	// EBO 存储的是顶点索引序列，而非顶点数据本身。
	// drawElement() 按 EBO 中的顺序读取顶点，避免重复存储共享顶点。
	// EBO 绑定类型为 ELEMENT_ARRAY_BUFFER（区别于 ARRAY_BUFFER）。
	// =====================================================================

	// 创建一块 GPU 缓冲区，拿到其 ID
	ebo = sgl->genBuffer();
	// 绑定为当前索引缓冲目标：GPU::mCurrentEBO = ebo
	sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, ebo);
	// 上传索引数据到当前绑定的 EBO（3 个 uint32_t = 12 字节）
	sgl->bufferData(ELEMENT_ARRAY_BUFFER, sizeof(uint32_t) * 3, indices);
	// 解绑 EBO，防止后续误操作修改
	sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, 0);

	// =====================================================================
	// 5. 创建 VAO（顶点数组对象）并绑定
	//
	// VAO 是一个"属性布局记录簿"：
	//   后续 vertexAttributePointer() 调用会将其绑定的 VBO ID 和读取规则
	//   （location / itemSize / stride / offset）记录到当前绑定的 VAO 中。
	//   绘制时 bindVertexArray(vao) 即可恢复全部顶点属性布局，无需重复设置。
	// =====================================================================

	// 创建 VAO 对象，拿到其 ID
	vao = sgl->genVertexArray();
	// 绑定当前 VAO 到 GPU 上下文：GPU::mCurrentVAO = vao
	sgl->bindVertexArray(vao);

	// =====================================================================
	// 6. 创建 3 个 VBO（顶点缓冲对象）并上传顶点数据，分别保存 位置，颜色，UV。
	// =====================================================================

	// --- 6a. 位置 VBO：location=0，每个顶点 3 个 float ---
	auto positionVbo = sgl->genBuffer();              // 创建 GPU 缓冲区，拿到 ID
	sgl->bindBuffer(ARRAY_BUFFER, positionVbo);       // 绑定为当前属性目标：GPU::mCurrentVBO = positionVbo
	sgl->bufferData(ARRAY_BUFFER, sizeof(float) * 9, positions); // 上传 9 个 float（3 顶点 * 3 分量）
	// 将当前 VBO(mCurrentVBO) 注册为 location=0 的顶点属性来源：
	//   itemSize=3（每个属性的分量数），stride=12（相邻顶点间距，3*sizeof(float)），offset=0
	sgl->vertexAttributePointer(0, 3, 3 * sizeof(float), 0);

	// --- 6b. 颜色 VBO：location=1，每个顶点 4 个 float（RGBA） ---
	auto colorVbo = sgl->genBuffer();
	sgl->bindBuffer(ARRAY_BUFFER, colorVbo);           // GPU::mCurrentVBO = colorVbo
	sgl->bufferData(ARRAY_BUFFER, sizeof(float) * 12, colors); // 上传 12 个 float（3 顶点 * 4 分量）
	// 将当前 VBO(mCurrentVBO) 注册为 location=1 的顶点属性来源
	sgl->vertexAttributePointer(1, 4, 4 * sizeof(float), 0);

	// --- 6c. UV VBO：location=2，每个顶点 2 个 float ---
	// 注意：UV 数据当前未在 DefaultShader 中使用，但已完成完整绑定，
	// 为后续纹理采样章节做好准备
	auto uvVbo = sgl->genBuffer();
	sgl->bindBuffer(ARRAY_BUFFER, uvVbo);               // GPU::mCurrentVBO = uvVbo
	sgl->bufferData(ARRAY_BUFFER, sizeof(float) * 6, uvs); // 上传 6 个 float（3 顶点 * 2 分量）
	// 将当前 VBO(mCurrentVBO) 注册为 location=2 的顶点属性来源
	sgl->vertexAttributePointer(2, 2, 2 * sizeof(float), 0);

	// =====================================================================
	// 7. 解绑 VBO 与 VAO，完成初始化
	//
	// 解绑后不影响 VAO 内部已记录的内容（VBO ID / 属性读取规则已经持久化），
	// 仅重置 GPU 的当前状态（mCurrentVBO=0, mCurrentVAO=0），防止误操作。
	// =====================================================================
	sgl->bindBuffer(ARRAY_BUFFER, 0);    // 解绑 ARRAY_BUFFER
	sgl->bindVertexArray(0);             // 解绑 VAO
}

int main(int argc, char** argv) {
	// 初始化 GPU 渲染表面：分配 FrameBuffer（WIDTH × HEIGHT 像素）并预计算屏幕映射矩阵
	sgl->initSurface(WIDTH, HEIGHT);

	// 管线初始化：创建 Shader / VBO / VAO / EBO 并上传顶点数据
	prepare();

	auto ui = AppWindow::create();

	// 使用 Slint 的 Timer 驱动渲染循环，约 60FPS
	slint::Timer renderTimer(std::chrono::milliseconds(16), [&]() {
		render();

		//将 FrameBuffer 的像素数据转换为 Slint Image
		//注意：项目中的 RGBA 布局现在是 R,G,B,A，与 slint::Rgba8Pixel 一致
		slint::SharedPixelBuffer<slint::Rgba8Pixel> pixelBuffer(
			WIDTH, HEIGHT,
			reinterpret_cast<slint::Rgba8Pixel*>(sgl->getColorBuffer())
		);
		slint::Image image(pixelBuffer);
		ui->set_render_image(image);
	});

	ui->run();

	delete shader;

	return 0;
}
