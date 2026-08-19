## 1. 前置与基线

- [ ] 1.1 完成 `move-interactions-to-camera` 的 5.1–5.5 人工验证,锁定 Slint 版基线行为
- [x] 1.2 备份 `ui.slint`、`main.cpp`、`CMakeLists.txt`(仓库尚无 Git 历史)

## 2. 构建系统切换

- [x] 2.1 `CMakeLists.txt` 改为 `find_package(Qt6 REQUIRED COMPONENTS Quick)` + `qt_standard_project_setup()`
- [x] 2.2 用 `qt_add_qml_module(softRenderer_22 URI SoftRenderer QML_FILES ui/main.qml)`,移除 Slint 的查找、`slint_target_sources` 与链接,保留两个渲染库子目录与纹理资源复制
- [x] 2.3 在全新构建目录 configure,确认 Qt6 Quick 被找到且 AUTOMOC 生效
- [x] 2.4 修改 `build.sh`:移除 Slint SDK 定位、`Slint_DIR` 传参与 fontconfig 静态库补链,保留过期缓存检测与一键构建/运行

## 3. QML 界面

- [x] 3.1 新建 `ui/main.qml`:根节点 `ApplicationWindow`,800×600、黑色背景、内部 `Item { focus: true }`
- [x] 3.2 `Image` 铺满窗口,`source: "image://renderer/frame?t=" + bridge.frameNumber`,`smooth: false`
- [x] 3.3 `Keys.onPressed/onReleased` + `keyDirection` 函数,把 W/A/S/D 与方向键映射为 0–3,其余按键忽略
- [x] 3.4 `MouseArea`:`acceptedButtons` 为左键|中键;左键+Ctrl 按下→orbit 按下、左键松开→orbit 松开;中键按下/松开→pan;`onPositionChanged`→mouseMoved;`onWheel`→scrolled(angleDelta.y / 2)
- [x] 3.5 `Component.onCompleted` 中 `forceActiveFocus()`,Wayland 下用 `Qt.callLater` 兜底

## 4. C++ 桥接

- [x] 4.1 新增 `ui/rendererbridge.h/.cpp`:`QObject` + `Q_INVOKABLE` 槽 + 只读 `frameNumber` 属性
- [x] 4.2 槽函数转发 `Camera`:orbit/pan 按下松开、`mouseMoved(x, y, HEIGHT)`、`scrolled`(仅 `!isPanActive()` 时缩放)、方向码按键
- [x] 4.3 内部 16ms `QTimer`:计算 dt(上限 0.1s)→ `camera->update(dt)` → `render()` → 更新快照与帧号
- [x] 4.4 `QQuickImageProvider`:`image://renderer` 返回互斥锁保护下的快照拷贝,用 `Format_BGRA8888` 零拷贝包装帧缓冲
- [x] 4.5 重写 `main.cpp`:`QGuiApplication`、`QQmlApplicationEngine`、注册 provider 与 `bridge`,以 `app.exec()` 取代 Slint 事件循环,保留 `prepare()` 与退出清理

## 5. 删除与验证

- [x] 5.1 删除 `ui.slint`,移除 `ui.h`/Slint 头文件与相关引用
- [x] 5.2 全新构建目录编译链接通过,无 Slint SDK 残留依赖
- [ ] 5.3 运行验证:窗口 800×600、渲染结果逐像素一致、无插值平滑
- [ ] 5.4 键盘验证:W/A/S/D 与方向键平移、多键组合不加速、启动后首次按键即可响应
- [ ] 5.5 鼠标验证:Ctrl+左键环绕、普通左键/右键无响应、中键 1:1 平移、中键按住期间滚轮失效、滚轮每格 0.85 且距离钳制在 [0.2, 20]
- [x] 5.6 `openspec validate convert-ui-to-qml --strict --no-interactive` 通过
- [ ] 5.7 删除实施前备份的临时文件
