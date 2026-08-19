## Why

当前演示程序的界面层由 Slint(`ui.slint` + `slint::Timer` + `SharedPixelBuffer`)承担,而系统已安装 Qt 6.11.1 及完整 QML 运行时。把 UI 层迁移到 Qt6 QML,可以让项目只保留一套 C++ 工具链和 QML 调试/设计工具,同时保持软件渲染器和相机交互的行为逐像素一致。

## What Changes

- 删除 `ui.slint` 与 Slint SDK 依赖,新增 `ui/main.qml` 作为唯一的窗口与输入层。
- 重写 `main.cpp`:用 `QQmlApplicationEngine` 取代 `AppWindow`,用 `QTimer` 取代 `slint::Timer`,并新增 `RendererBridge`(`QObject`)承载全部输入槽与帧推送。
- 新增 QML 图像提供者,把软件渲染器的帧缓冲以 `QImage` 送入 QML `Image`(关闭平滑,保留像素化观感)。
- 顶层 `CMakeLists.txt` 移除 `find_package(Slint)`/`slint_target_sources`,改为 `find_package(Qt6 COMPONENTS Quick)` + `qt_add_qml_module`。
- **BREAKING**:构建不再依赖 Slint SDK;`ui.slint` 文件被删除。
- `application/`、`gpu/`、`math/`、`global/` 四个目录与其中全部渲染/相机代码保持不变。

## Capabilities

### New Capabilities
- `qml-ui`:基于 Qt6 Quick 的展示与输入层——以约 60Hz 显示软件渲染帧缓冲,并把键盘/鼠标手势原样转发给 `Camera`,保持现有交互契约,同时以 Qt6 Quick 作为构建与运行依赖。

### Modified Capabilities

无。本次迁移要求屏幕上的可观察行为与现状一致,不改变任何交互需求。

## Impact

- `main.cpp`:移除 Slint 头文件/组件创建/回调注册/`SharedPixelBuffer` 转换,改为 Qt 事件循环、`RendererBridge` 与 QML 图像提供者接线。
- `ui.slint`:删除。
- 新增 `ui/main.qml`、`ui/rendererbridge.h`、`ui/rendererbridge.cpp`。
- `CMakeLists.txt`:Qt6 Quick 取代 Slint;`applicationLib_22` 与 `gpuLib_22` 的链接不变。
- `build.sh`:移除 Slint SDK 定位、`Slint_DIR` 传参与 fontconfig 补链,只保留 Qt6 系统依赖的一键构建/运行。
- 依赖:去掉 Slint,新增 Qt6(Quick、Qml,自动经 `qt_add_qml_module` 链接)。
- 验证:复用 `move-interactions-to-camera` 的 5.1–5.5 人工验收项,确认 QML 版五个手势与 Slint 版行为一致。
