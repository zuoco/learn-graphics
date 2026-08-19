#include "frameview.h"

#include <QMutexLocker>
#include <QPainter>

FrameView::FrameView(QQuickItem* parent)
    : QQuickPaintedItem(parent)
{
    // 首帧到达前填充黑色,与窗口背景一致
    setFillColor(Qt::black);
}

void FrameView::presentFrame(const QImage& frame)
{
    {
        QMutexLocker locker(&mFrameMutex);

        // QImage 隐式共享,这里只共享数据,无需深拷贝
        mFrame = frame;
    }

    // GUI 线程触发重绘
    update();
}

void FrameView::paint(QPainter* painter)
{
    QMutexLocker locker(&mFrameMutex);

    if (mFrame.isNull()) {
        // 先把整个控件区域填成黑色
        painter->fillRect(boundingRect(), Qt::black);
        return;
    }

    painter->drawImage(boundingRect(), mFrame);
}


// boundingRect() 是 QQuickItem提供的一个成员函数，返回控件自身局部坐标系下的包围矩形，通常就是 QRectF(0, 0, width(), height())——即“这个控件占据的矩形区域”。
