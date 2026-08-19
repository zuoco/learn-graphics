#pragma once

#include <QImage>
#include <QMutex>
#include <QObject>
#include <QQuickImageProvider>
#include <chrono>

class QTimer;

// 相机/渲染器与 QML 之间的桥：转发输入、驱动渲染循环并发布帧快照
class RendererBridge : public QObject {
	Q_OBJECT
	Q_PROPERTY(int frameNumber READ frameNumber NOTIFY frameNumberChanged)

public:
	explicit RendererBridge(QObject* parent = nullptr);
	~RendererBridge() override;

	// 当前渲染帧的序号，QML 用它拼 image:// 地址以绕过图像缓存
	int frameNumber() const { return mFrameNumber; }

	// 供图像提供者读取：返回当前快照的深拷贝
	QImage latestFrame() const;

	Q_INVOKABLE void orbitPressed(int x, int y);
	Q_INVOKABLE void orbitReleased(int x, int y);
	Q_INVOKABLE void panPressed(int x, int y);
	Q_INVOKABLE void panReleased(int x, int y);
	Q_INVOKABLE void mouseMoved(int x, int y);
	Q_INVOKABLE void scrolled(float deltaY);
	Q_INVOKABLE void keyPressed(int direction);
	Q_INVOKABLE void keyReleased(int direction);

signals:
	void frameNumberChanged();

private slots:
	void tick();

private:
	QTimer*	mTimer{ nullptr };
	QImage	mSnapshot;
	mutable QMutex	mSnapshotMutex;
	int	mFrameNumber{ 0 };
	std::chrono::steady_clock::time_point mLastTime;
};

// image://renderer 提供者：requestImage 可能运行在渲染线程，只在锁内拷贝快照
class FrameImageProvider : public QQuickImageProvider {
public:
	explicit FrameImageProvider(RendererBridge* bridge)
		: QQuickImageProvider(QQuickImageProvider::Image)
		, mBridge(bridge) {}

	QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override;

private:
	RendererBridge* mBridge{ nullptr };
};
