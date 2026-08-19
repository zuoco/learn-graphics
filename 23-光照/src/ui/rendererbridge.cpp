#include "rendererbridge.h"

#include <QTimer>

#include "../application/application.h"
#include "../global/base.h"
#include "../gpu/frameBuffer.h"
#include "../gpu/gpu.h"
#include "frameview.h"

// main.cpp 中定义的全局渲染状态
extern Camera* camera;
extern uint32_t WIDTH;
extern uint32_t HEIGHT;

extern void render();


// ============================================================
// RendererBridge
// ============================================================

RendererBridge::RendererBridge(QObject* parent)
    : QObject(parent)
{
    // --------------------------------------------------------
    // 创建渲染定时器
    // --------------------------------------------------------

    mTimer = new QTimer(this);

    mTimer->setInterval(16);
    mTimer->setTimerType(Qt::PreciseTimer);

    connect(
        mTimer,
        &QTimer::timeout,
        this,
        &RendererBridge::tick
    );

    /*
     * 注意：
     *
     * 这里启动渲染循环。
     *
     * RendererBridge 是在 QGuiApplication 创建之后、
     * QML engine 创建之后创建的，所以事件循环已经准备好了。
     */
    mTimer->start();
}


RendererBridge::~RendererBridge()
{
    if (mTimer) {
        mTimer->stop();
    }
}


// ============================================================
// Viewport
// ============================================================

void RendererBridge::setViewport(FrameView* viewport)
{
    mViewport = viewport;
}


// ============================================================
// Input
// ============================================================

void RendererBridge::mousePressed(int x, int y)
{
    app->onRMouseDown(x, y);
}


void RendererBridge::mouseReleased(int x, int y)
{
    app->onRMouseUp(x, y);
}


void RendererBridge::mouseMoved(int x, int y)
{
    app->onMouseMove(x, y);
}


void RendererBridge::keyPressed(const QString& key)
{
    if (!key.isEmpty()) {
        app->onKeyDown(key.at(0).toLatin1());
    }
}


void RendererBridge::keyReleased(const QString& key)
{
    if (!key.isEmpty()) {
        app->onKeyUp(key.at(0).toLatin1());
    }
}


// ============================================================
// Render loop
// ============================================================

void RendererBridge::tick()
{
    if (!camera) {
        return;
    }

    if (!sgl) {
        return;
    }

    // --------------------------------------------------------
    // 更新相机: 更新相关的矩阵
    // --------------------------------------------------------
    camera->update();

    // --------------------------------------------------------
    // 执行软件渲染
    // --------------------------------------------------------
    render();

    // --------------------------------------------------------
    // 获取 FrameBuffer
    // --------------------------------------------------------
    FrameBuffer* framebuffer = sgl->getFrameBuffer();

    if (!framebuffer) {
        return;
    }

    const RGBA* src = framebuffer->mColorBuffer;

    if (!src) {
        return;
    }

    // --------------------------------------------------------
    // BGRA / RGBA -> QImage
    // --------------------------------------------------------
    QImage frame(
        static_cast<int>(WIDTH),
        static_cast<int>(HEIGHT),
        QImage::Format_RGBA8888
    );

    uchar* dst = frame.bits();

    for (uint32_t i = 0; i < WIDTH * HEIGHT; ++i) {
        dst[i * 4 + 0] = src[i].mR;
        dst[i * 4 + 1] = src[i].mG;
        dst[i * 4 + 2] = src[i].mB;
        dst[i * 4 + 3] = src[i].mA;
    }

    // --------------------------------------------------------
    // 投递最新帧
    // --------------------------------------------------------
    if (mViewport) {
        mViewport->presentFrame(frame);
    }
}
