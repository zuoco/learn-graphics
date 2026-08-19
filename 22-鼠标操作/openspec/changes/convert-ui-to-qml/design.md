## Context

动机见 proposal.md。现状与约束:

- UI 层只有三处:`ui.slint`(窗口与事件转发)、`main.cpp`(回调接线 + `slint::Timer` + `SharedPixelBuffer` 逐像素 BGRA→RGBA 转换)、顶层 `CMakeLists.txt`(Slint SDK 查找与 `slint_target_sources`)。
- `applicationLib_22` 与 `gpuLib_22` 是纯 C++ 库,不引用任何 UI 框架;`Camera` 已承担全部交互状态机,方向码为 0=上/1=下/2=左/3=右,滚轮以 `ZOOM_NOTCH_DELTA=60` 归一化,平移期间由 `isPanActive()` 屏蔽缩放。
- 系统已安装 Qt 6.11.1(`qtdeclarative` 完整,含 wayland/xcb 平台插件),CMake 配置位于 `/usr/lib64/cmake/Qt6*`。
- 帧缓冲的 `RGBA` 结构(global/base.h)在内存中按 B、G、R、A 排列,与 `QImage::Format_BGRA8888` 一致。

## Goals / Non-Goals

**Goals:**

- 只替换展示与输入层,渲染结果与五个手势的可观察行为保持逐像素一致。
- 构建从 Slint 切换到 Qt6 Quick,相机与软件渲染器源码零改动。
- 帧上传路径清晰、线程安全,且不引入 QPainter 间接层。

**Non-Goals:**

- 不新增任何 UI 功能(无 HUD、参数面板、主题、窗口缩放策略变更)。
- 不重构 `Camera`/`GPU` 接口,不调整缩放/平移/环绕的数学。
- 不做跨平台打包部署(windeployqt/macdeployqt 等)。
- 不删除磁盘上的 `slint/` SDK 目录,仅解除引用。

## Decisions

### 1. 宿主:QQmlApplicationEngine + ApplicationWindow

`main.qml` 根节点用 `ApplicationWindow`,`qt_add_qml_module(URI SoftRenderer)` 把 QML 打进资源文件。实施时发现 Qt 6.11.1 对子目录 QML 文件的模块类型注册(qmldir 条目)不可靠,`loadFromModule` 找不到 `Main`,故改为按资源 URL 直接加载 `qrc:/SoftRenderer/ui/main.qml`,功能等价。备选 `QQuickView` 也能用,但 ApplicationWindow 提供标准窗口语义且与 `qt_add_qml_module` 集成最顺;`QQuickWidget` 只在需要嵌入 widgets 时才值得,这里不引入 widgets。

### 2. 帧通道:QQuickImageProvider + 帧号查询参数

QML 端 `Image { source: "image://renderer/frame?t=" + bridge.frameNumber; smooth: false }`,每帧递增 `frameNumber` 以绕过图像缓存。`RendererBridge` 内部持有互斥锁保护的 `QImage` 快照:定时器每帧把 GPU 帧缓冲以 `Format_BGRA8888` 零拷贝包装后做一次深拷贝存入快照,provider 的 `requestImage` 在锁内返回该快照的拷贝。

备选方案对比:

- 上下文 `QImage` 属性直接绑定:QML `Image.source` 是 url 类型,无法直接消费 `QImage` 属性,还要绕一层转换,不如 provider 直接。
- 自定义 `QSGTextureNode`:最省拷贝、性能最好,但需要手写 scene graph 节点与纹理生命周期,对教学项目过重。
- `QQuickPaintedItem`:最易写但每帧经 QPainter 栅格化,开销最大。

选 provider 是因为它惯用、简单,且 800×600×4 字节/帧的拷贝成本在桌面端可忽略。`requestImage` 可能运行在渲染线程,因此必须用锁+拷贝而不是直接暴露帧缓冲指针,这一点写进实现约束。

### 3. C++ 桥:RendererBridge(QObject)

`RendererBridge` 以 `engine.rootContext()->setContextProperty("bridge", ...)` 暴露给 QML,提供:

- `Q_INVOKABLE` 槽:orbit 按下/松开、pan 按下/松开、mouseMoved(x, y)、scrolled(deltaY)、key 按下/松开(方向码 0–3)。
- 只读属性 `frameNumber`(`NOTIFY`),供 QML 拼 `image://` 地址。
- 内部 16ms `QTimer`:按现有逻辑计算 dt(上限 0.1s)→ `camera->update(dt)` → `render()` → 刷新快照与帧号。

槽函数直接转发给现有全局 `Camera`/`GPU`,保留 `main.cpp` 里的语义:scrolled 仅在 `!camera->isPanActive()` 时调用 `onWheelScroll`,mouseMoved 传入 `HEIGHT`。

### 4. QML 输入映射(逐条对照 ui.slint)

- 键盘:`Item { focus: true }` + `Keys.onPressed/onReleased`,JS 函数把 `Qt.Key_W/A/S/D/Up/Down/Left/Right` 映射为方向码 0–3,其余忽略。
- 鼠标:`MouseArea { acceptedButtons: Qt.LeftButton | Qt.MiddleButton }`;按下时左键+Ctrl→orbit 按下,中键→pan 按下;松开时左键无条件→orbit 松开、中键→pan 松开(与 Slint 中"按下判定修饰键、松开不看修饰键"完全一致);`onPositionChanged` 转发坐标;`onWheel` 转发 `wheel.angleDelta.y / 2`。
- 滚轮单位换算:Qt 每格 `angleDelta.y ≈ 120`,而相机以 60 为一格(`ZOOM_NOTCH_DELTA=60`),除 2 后保持"每格缩放 0.85"不变。
- 焦点:`Component.onCompleted` 中 `forceActiveFocus()`;Wayland 下必要时用 `Qt.callLater` 延迟到窗口激活后,保底可用 `QT_QPA_PLATFORM=xcb` 运行。

### 5. 构建:CMake 换成 Qt6 Quick

- 删除 `CMAKE_PREFIX_PATH`/`find_package(Slint)`/`slint_target_sources`/`Slint::Slint`。
- `find_package(Qt6 REQUIRED COMPONENTS Quick)` + `qt_standard_project_setup()`(自动开启 AUTOMOC,处理桥的 `Q_OBJECT`)。
- `qt_add_qml_module(softRenderer_22 URI SoftRenderer QML_FILES ui/main.qml)` 自动链接 `Qt6::Quick` 并生成 qrc。
- 保留 `add_subdirectory(application)`、`add_subdirectory(gpu)`、纹理资源复制与 C++17 设置,继续链接 `applicationLib_22`、`gpuLib_22`。
- `build.sh` 同步清理:删除 Slint SDK 定位、`-DSlint_DIR` 传参与静态库 fontconfig 补链;Qt6 由系统 CMake 配置直接发现,过期缓存检测与 `-c/-b/-r/-h` 选项保持不变。

### 6. main.cpp 重写

用 `QGuiApplication` + `app.exec()` 取代 Slint 事件循环;`prepare()` 与资源清理(纹理、图像、着色器、相机)保持原样,只把 `ui->run()` 之后的清理顺序并入 Qt 退出路径。`ui.slint` 与 `ui.h` 引用全部移除。

## Risks / Trade-offs

- [provider 的 `requestImage` 可能不在主线程执行] → 快照用互斥锁保护,并在锁内拷贝,绝不返回指向 GPU 帧缓冲的裸指针。
- [Wayland 下启动焦点可能不生效] → `forceActiveFocus` + `Qt.callLater`,必要时回退 xcb 平台(插件已安装)。
- [滚轮单位不一致导致缩放速度翻倍] → QML 侧除 2,spec 中"每格 0.85"作为验收点。
- [`Format_BGRA8888` 字节序与平台相关] → 实施时确认本机 Qt 6.11.1 的 `QImage` 枚举不含 `Format_BGRA8888`,故按预案回退为逐通道拷贝(`Format_RGBA8888`),与旧 Slint 路径一致。
- [行为一致性只能靠人工验收,项目尚无自动化测试] → 复用 `move-interactions-to-camera` 的 5.1–5.5 清单逐项验证。
- [两个进行中的变更同处一个仓库] → 本变更只动 `ui.slint`/`main.cpp`/`CMakeLists.txt`,与既有变更剩余的人工验证任务无文件冲突;实施前先确认现有 Slint 版交互验证通过,再移植,避免把未验证的行为带进 QML 版。
- [旧 `build/` 目录带有 Slint 配置] → 按 AGENTS.md 使用全新构建目录。

## Migration Plan

1. 在 Slint 版上完成 `move-interactions-to-camera` 的 5.1–5.5 人工验证,锁定基线行为。
2. 新增 `ui/main.qml`、`ui/rendererbridge.h/.cpp`,改写 `main.cpp` 与 `CMakeLists.txt`,删除 `ui.slint`。
3. 用全新构建目录 configure + build + 运行,按 spec 场景逐项验收。
4. 回滚方案:仓库暂无 Git 历史,实施前保留 `ui.slint` 与旧 `main.cpp`/`CMakeLists.txt` 的备份;Qt 侧改动全部可逆,Slint SDK 目录不动。
