#include <iostream>
#include <chrono>
#include "slint.h"
#include "application/application.h"
#include "gpu/gpu.h"
#include "gpu/dataStructures.h"

// 窗口尺寸
uint32_t WIDTH = 800;
uint32_t HEIGHT = 600;

// 渲染函数：每帧清空帧缓冲
// 后续章节会在此基础上添加绘制调用
void render() {
	sgl->clear();
}

// VBO/VAO ID，仅用于演示（本章只演示创建和删除）
uint32_t vbo = 0;
uint32_t vao = 0;

// 准备资源：创建并立即删除 VBO/VAO 以演示 API 用法
// 本章没有实际渲染
void prepare() {
	vbo = sgl->genBuffer();
	sgl->deleteBuffer(vbo);

	vao = sgl->genVertexArray();
	sgl->deleteVertexArray(vao);
}

// 帧更新回调：渲染一帧并将帧缓冲推送到 Slint 窗口
void frameUpdate() {
	render();

	FrameBuffer* fb = sgl->getFrameBuffer();
	if (!fb || !fb->mColorBuffer) {
		return;
	}

	// 将 RGBA 缓冲转换为 Slint Rgba8Pixel 缓冲
	// RGBA 结构体为 {mR, mG, mB, mA}，Slint Rgba8Pixel 为 {r, g, b, a}
	// 内存布局一致，可安全使用 reinterpret_cast
	slint::SharedPixelBuffer<slint::Rgba8Pixel> pixelBuffer(
		fb->mWidth, fb->mHeight,
		reinterpret_cast<slint::Rgba8Pixel*>(fb->mColorBuffer)
	);

	// 包装像素缓冲为 Slint 图像并更新 UI
	slint::Image image(pixelBuffer);
	app->updateRenderImage(image);
}

int main(int argc, char* argv[]) {
	// 初始化 Application 单例（创建 Slint 窗口）
	if (!app->initApplication(WIDTH, HEIGHT)) {
		return -1;
	}

	// 初始化 GPU 单例，分配内部帧缓冲
	sgl->initSurface(app->getWidth(), app->getHeight(), nullptr);

	prepare();

	// 定时器驱动渲染循环：每 16ms（约 60fps）调用一次 frameUpdate
	slint::Timer renderTimer(std::chrono::milliseconds(16), frameUpdate);

	// 进入 Slint 事件循环（阻塞直到窗口关闭）
	app->run();

	return 0;
}
