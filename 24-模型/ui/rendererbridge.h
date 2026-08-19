#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

class FrameView;
class QTimer;

/**
 * RendererBridge
 *
 * C++ 渲染器与 QML 之间的桥接对象。
 *
 * 职责：
 * 1. 驱动渲染循环
 * 2. 转发鼠标/键盘输入
 * 3. 把最新一帧交给 QML 侧的 FrameView 呈现
 */
class RendererBridge : public QObject
{
    // 让类进入 Qt 元对象系统,
    //   - 每个 QObject 子类都必须写，它让 moc（元对象编译器）为该类生成 staticMetaObject、信号槽连接、属性系统等代码。
    //   - Q_INVOKABLE 的方法（比如 setViewport、keyPressed）能被 QML 直接调用，靠的就是它。
    //   - 没有它，后面两个 QML 宏和所有 QML 侧调用都不成立。
    Q_OBJECT

    // QML_ELEMENT 让类型对 QML 可见,
    //   - 展开后实际上是 Q_CLASSINFO("QML.Element", "auto") —— 往元对象里写一条“此类应注册为 QML 类型”的标记。
    //   - qt_add_qml_module 在构建时调用 qmltyperegistrar 扫描带这个标记的头文件，生成类型注册代码和 qmltypes 文件；模块被加载时，注册才真正执行。
    //   - 效果：类名成为模块内的 QML 类型名。FrameView 因此可以在 QML 里写成 FrameView {} 实例化。
    QML_ELEMENT

    // QML_SINGLETON 声明它以单例方式暴露,
    //   - 展开后是 Q_CLASSINFO("QML.Singleton", "true") 加一些给注册器识别的辅助标记，作用是声明“这个类型以单例暴露”。
    //   - 它必须和 QML_ELEMENT（或 QML_NAMED_ELEMENT）配合才生效 —— 单例也是先得让类型对 QML 可见。这就是头文件里两个宏都写的原因，不是重复。
    //   - 效果：QML 里不能 RendererBridge {} 创建对象，只能直接 RendererBridge.setViewport(...) 访问；整个引擎只有一个实例，由 QQmlEngine 在首次访问时用默认构造函数创建并持有。
    //   - main.cpp 里 engine.singletonInstance<RendererBridge*>("SoftRenderer24", "RendererBridge") 拿到的就是这个单例 —— 它的构造函数启动了 16 ms 的 QTimer，所以渲染循环从这里开启。
    QML_SINGLETON

public:
    explicit RendererBridge(QObject* parent = nullptr);
    ~RendererBridge() override;

    // setViewport 是渲染桥接器与 QML 界面之间“互相找到对方”的握手函数：
    // C++ 侧不知道 QML 里画面显示在哪，QML 侧在界面创建好后把自己的显示控件交给 C++，之后每一帧都往这里投递。
    // 调用见 Main.qml
    Q_INVOKABLE void setViewport(FrameView* viewport);


    // ------------------------------------------------------------
    // 输入事件
    // ------------------------------------------------------------

    // 与 24 的 Application::onMouseDown(float, float) 签名对齐, 坐标用 float
    Q_INVOKABLE void mousePressed(float x, float y);
    Q_INVOKABLE void mouseReleased(float x, float y);
    Q_INVOKABLE void mouseMoved(float x, float y);
    Q_INVOKABLE void keyPressed(const QString& key);
    Q_INVOKABLE void keyReleased(const QString& key);

private slots:
    // 进行渲染, 构造函数中绑定为 mTimer 超时的槽函数
    void tick();

private:
    QTimer* mTimer = nullptr;

    // QPointer 是 Qt 的“自动清空”指针：如果 FrameView 被销毁（比如窗口关闭、界面重建），它会自动变成 nullptr，防止后面解引用悬垂指针。
    QPointer<FrameView> mViewport;
};
