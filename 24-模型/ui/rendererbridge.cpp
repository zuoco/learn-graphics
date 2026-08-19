#include "rendererbridge.h"

#include <QTimer>

#include <cstring>
#include <string>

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

void RendererBridge::mousePressed(float x, float y)
{
    APP->onMouseDown(x, y);
}


void RendererBridge::mouseReleased(float x, float y)
{
    APP->onMouseUp(x, y);
}


void RendererBridge::mouseMoved(float x, float y)
{
    APP->onMouseMove(x, y);
}


void RendererBridge::keyPressed(const QString& key)
{
    if (!key.isEmpty()) {
        APP->onKeyDown(std::string(1, key.at(0).toLatin1()));
    }
}


void RendererBridge::keyReleased(const QString& key)
{
    if (!key.isEmpty()) {
        APP->onKeyUp(std::string(1, key.at(0).toLatin1()));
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
    // RGBA -> QImage
    // --------------------------------------------------------
    // RGBA{byte mR,mG,mB,mA} 与 QImage::Format_RGBA8888 内存布局一致,
    // 可以直接 memcpy, 不需要逐像素转换
    QImage frame(
        static_cast<int>(WIDTH),
        static_cast<int>(HEIGHT),
        QImage::Format_RGBA8888
    );

    std::memcpy(frame.bits(), src, WIDTH * HEIGHT * sizeof(RGBA));

    // --------------------------------------------------------
    // 投递最新帧
    // --------------------------------------------------------
    if (mViewport) {
        mViewport->presentFrame(frame);
    }
}
