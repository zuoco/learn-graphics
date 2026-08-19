#pragma once

#include <QImage>
#include <QMutex>
#include <QQuickPaintedItem>
#include <QtQmlIntegration/qqmlintegration.h>

/**
 * FrameView
 *
 * 用 QQuickPaintedItem 呈现软件渲染器的输出帧。
 * 相比 Image + QQuickImageProvider, 每帧直接在场景图中重绘, 由 Qt 双缓冲统一合成, 不会出现整图重载造成的闪动。  
 *
 */
class FrameView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit FrameView(QQuickItem* parent = nullptr);

    // GUI 线程调用, 提交最新帧并请求重绘
    void presentFrame(const QImage& frame);

    // 渲染线程回调, 绘制当前帧
    void paint(QPainter* painter) override;

private:
    QImage mFrame;

    // presentFrame(GUI 线程) 与 paint(渲染线程) 之间同步
    mutable QMutex mFrameMutex;
};
