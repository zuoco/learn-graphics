#include <slint.h>
#include "app.h"
#include <iostream>
#include "application/application.h"
#include "gpu/gpu.h"
#include "gpu/dataStructures.h"

uint32_t WIDTH = 800;
uint32_t HEIGHT = 600;

void render() {
	sgl->clear();
}

uint32_t positionVbo = 0;
uint32_t colorVbo = 0;
uint32_t uvVbo = 0;

uint32_t ebo = 0;

uint32_t vao = 0;

void prepare() {
	// 三角形的三个顶点位置
	float positions[] = {
		-0.5f, -0.5f, 0.0f,
		-0.5f, 0.5f, 0.0f,
		0.5f, -0.5f, 0.0f,
	};

	// 每个顶点的颜色（RGBA）
	float colors[] = {
		1.0f, 0.0f, 0.0f, 1.0f,
		0.0f, 1.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f, 1.0f,
	};

	// 纹理坐标
	float uvs[] = {
		0.0f, 0.0f,
		0.0f, 1.0f,
		1.0f, 0.0f,
	};

	// 索引数据：定义三角形由哪些顶点组成
	uint32_t indices[] = { 0, 1, 2 };

	
	// ======================================================================
	// 1. EBO
	// ======================================================================

	// 创建一块缓存区，用来存放 EBO，并拿到其 ID
	ebo = sgl->genBuffer();         
	// 绑定为当前目标：mCurrentEBO = ebo                                 
	sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, ebo);      
	// 上传索引数据到当前绑定的缓冲：也就是 mCurrentEBO 对应的缓存区               
	sgl->bufferData(ELEMENT_ARRAY_BUFFER, sizeof(uint32_t) * 3, indices); 
	// 解绑，防止误操作修改
	sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, 0);                        


	// ===========================================================================
	// 2. VAO
	// ===========================================================================

	// 创建 VAO 对象，并拿到其 ID
	vao = sgl->genVertexArray();
	// 绑定当前vao ID 到 mCurrentVAO，也就是绑定到上下文，便于下一步操作
	sgl->bindVertexArray(vao);


	// ===========================================================================
	// 3. VBO
	// ===========================================================================

	// 位置 VBO：location=0，每个顶点 3 个 float
	auto positionVbo = sgl->genBuffer();
	sgl->bindBuffer(ARRAY_BUFFER, positionVbo);
	sgl->bufferData(ARRAY_BUFFER, sizeof(float) * 9, positions);
	// 设置定点位置的 VAO 属性
	sgl->vertexAttributePointer(0, 3, 3 * sizeof(float), 0);

	// 颜色 VBO：location=1，每个顶点 4 个 float（RGBA）
	auto colorVbo = sgl->genBuffer();
	sgl->bindBuffer(ARRAY_BUFFER, colorVbo);
	sgl->bufferData(ARRAY_BUFFER, sizeof(float) * 12, colors);
	// 设置定点颜色的 VAO 属性
	sgl->vertexAttributePointer(1, 4, 4 * sizeof(float), 0);

	// UV VBO：location=2，每个顶点 2 个 float
	auto uvVbo = sgl->genBuffer();
	sgl->bindBuffer(ARRAY_BUFFER, uvVbo);
	sgl->bufferData(ARRAY_BUFFER, sizeof(float) * 6, uvs);
	// 设置顶点纹理坐标的 VAO 属性
	sgl->vertexAttributePointer(2, 2, 2 * sizeof(float), 0);

	// 解绑，完成 VAO 配置
	sgl->bindBuffer(ARRAY_BUFFER, 0);
	sgl->bindVertexArray(0);

	// ===============================================================================
	// 4. 查看结果
	// ===============================================================================
	sgl->printVAO(vao);
}

int main(int argc, char* argv[]) {
	auto ui = AppWindow::create();

	if (!app->init(WIDTH, HEIGHT)) {
		return -1;
	}

	sgl->initSurface(app->getWidth(), app->getHeight(), app->getCanvas());

	// 创建 VBO/VAO/EBO 并上传顶点数据（本章核心）
	prepare();

	render();
	slint::SharedPixelBuffer<slint::Rgba8Pixel> buffer(
		WIDTH, HEIGHT,
		reinterpret_cast<slint::Rgba8Pixel*>(app->getCanvas()));
	ui->set_framebuffer(slint::Image(buffer));

	slint::Timer timer;
	timer.start(slint::TimerMode::Repeated, std::chrono::milliseconds(16), [&]() {
		render();
		slint::SharedPixelBuffer<slint::Rgba8Pixel> frameBuffer(
			WIDTH, HEIGHT,
			reinterpret_cast<slint::Rgba8Pixel*>(app->getCanvas()));
		ui->set_framebuffer(slint::Image(frameBuffer));
	});

	ui->run();
	return 0;
}
