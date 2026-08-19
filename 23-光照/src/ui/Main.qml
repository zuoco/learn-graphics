import QtQuick
import QtQuick.Controls
import SoftRenderer

ApplicationWindow {
    id: root

    width: 800
    height: 600
    title: "Soft Renderer - Lighting"
    color: "black"
    visible: true

    // 把按键映射为 Camera 使用的字符：w/a/s/d，未匹配返回空串
    function keyChar(key) {
        switch (key) {
        case Qt.Key_W:
            return 'w';
        case Qt.Key_A:
            return 'a';
        case Qt.Key_S:
            return 's';
        case Qt.Key_D:
            return 'd';
        default:
            return '';
        }
    }

    Item {
        id: inputSurface
        anchors.fill: parent
        focus: true

        Component.onCompleted: {
            // Wayland 下延迟到窗口激活后再取焦点，保证首次按键即可响应
            Qt.callLater(function() {
                inputSurface.forceActiveFocus();
            });
        }

        Keys.onPressed: function(event) {
            var key = root.keyChar(event.key);
            if (key !== '') {
                RendererBridge.keyPressed(key);
                event.accepted = true;
            }
        }

        Keys.onReleased: function(event) {
            var key = root.keyChar(event.key);
            if (key !== '') {
                RendererBridge.keyReleased(key);
                event.accepted = true;
            }
        }

        FrameView {
            id: viewport
            anchors.fill: parent

            // Component.onCompleted 表示 FrameView 在 QML 里已经创建完成，
            // 此时把自身（id: viewport）传给单例 RendererBridge。QML 引擎按元类型系统把对象转成 FrameView*，
            // 因为 FrameView 有 QML_ELEMENT，这个类型转换是合法的。
            Component.onCompleted: {
                RendererBridge.setViewport(viewport);
            }
        }

        MouseArea {
            id: mouseSurface
            anchors.fill: parent
            acceptedButtons: Qt.RightButton
            hoverEnabled: true

            onPressed: function(mouse) {
                RendererBridge.mousePressed(mouse.x, mouse.y);
            }

            onReleased: function(mouse) {
                RendererBridge.mouseReleased(mouse.x, mouse.y);
            }

            onPositionChanged: function(mouse) {
                RendererBridge.mouseMoved(mouse.x, mouse.y);
            }
        }
    }
}
