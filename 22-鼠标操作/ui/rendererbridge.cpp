#include "rendererbridge.h"

#include <QTimer>
#include <utility>

#include "../application/camera.h"
#include "../global/base.h"
#include "../gpu/frameBuffer.h"
#include "../gpu/gpu.h"

// main.cpp 中定义的全局渲染状态与入口
extern Camera* camera;
extern uint32_t WIDTH;
extern uint32_t HEIGHT;
extern void render();

RendererBridge::RendererBridge(QObject* parent)
	: QObject(parent) {
	mLastTime = std::chrono::steady_clock::now();

	// 16ms 定时器 ≈ 60Hz，保留原 Slint 版的帧时间结算逻辑
	mTimer = new QTimer(this);
	mTimer->setInterval(16);
	mTimer->setTimerType(Qt::PreciseTimer);
	connect(mTimer, &QTimer::timeout, this, &RendererBridge::tick);
	mTimer->start();
}

RendererBridge::~RendererBridge() = default;

QImage RendererBridge::latestFrame() const {
	QMutexLocker locker(&mSnapshotMutex);
	return mSnapshot.copy();
}

void RendererBridge::orbitPressed(int x, int y) {
	camera->onOrbitDown(x, y);
}

void RendererBridge::orbitReleased(int, int) {
	camera->onOrbitUp();
}

void RendererBridge::panPressed(int x, int y) {
	camera->onPanDown(x, y);
}

void RendererBridge::panReleased(int, int) {
	camera->onPanUp();
}

void RendererBridge::mouseMoved(int x, int y) {
	camera->onMouseMove(x, y, static_cast<float>(HEIGHT));
}

void RendererBridge::scrolled(float deltaY) {
	// 平移激活期间忽略缩放，与原 Slint 版回调一致
	if (!camera->isPanActive()) {
		camera->onWheelScroll(deltaY, camera->getOrbitTarget());
	}
}

void RendererBridge::keyPressed(int direction) {
	camera->onKeyDown(direction);
}

void RendererBridge::keyReleased(int direction) {
	camera->onKeyUp(direction);
}

void RendererBridge::tick() {
	// 帧率无关的时间差，长停顿上限 0.1s
	auto now = std::chrono::steady_clock::now();
	float dt = std::chrono::duration<float>(now - mLastTime).count();
	mLastTime = now;
	if (dt > 0.1f) {
		dt = 0.1f;
	}

	camera->update(dt);
	render();

	// Qt 6.11 无 Format_BGRA8888，逐通道把 BGRA 帧缓冲转为 Format_RGBA8888
	FrameBuffer* framebuffer = sgl->getFrameBuffer();
	const RGBA* src = framebuffer->getColorBuffer();

	QImage frame(static_cast<int>(WIDTH), static_cast<int>(HEIGHT), QImage::Format_RGBA8888);
	uchar* dst = frame.bits();
	for (uint32_t i = 0; i < WIDTH * HEIGHT; ++i) {
		dst[i * 4 + 0] = src[i].mR;
		dst[i * 4 + 1] = src[i].mG;
		dst[i * 4 + 2] = src[i].mB;
		dst[i * 4 + 3] = src[i].mA;
	}

	{
		QMutexLocker locker(&mSnapshotMutex);
		mSnapshot = std::move(frame);
	}

	++mFrameNumber;
	emit frameNumberChanged();
}

QImage FrameImageProvider::requestImage(const QString&, QSize* size, const QSize&) {
	if (size) {
		*size = QSize(static_cast<int>(WIDTH), static_cast<int>(HEIGHT));
	}
	return mBridge->latestFrame();
}
