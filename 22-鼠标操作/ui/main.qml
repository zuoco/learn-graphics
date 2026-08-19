import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: root

    width: 1920
    height: 1080
    title: "Soft Renderer - Camera Interaction"
    color: "black"
    visible: true

    // 把按键统一映射为方向码： 0=上 1=下 2=左 3=右，未匹配返回 -1
    function keyDirection(key) {
        switch (key) {
        case Qt.Key_W:
        case Qt.Key_Up:
            return 0;
        case Qt.Key_S:
        case Qt.Key_Down:
            return 1;
        case Qt.Key_A:
        case Qt.Key_Left:
            return 2;
        case Qt.Key_D:
        case Qt.Key_Right:
            return 3;
        default:
            return -1;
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
            var direction = root.keyDirection(event.key);
            if (direction !== -1) {
                bridge.keyPressed(direction);
                event.accepted = true;
            }
        }

        Keys.onReleased: function(event) {
            var direction = root.keyDirection(event.key);
            if (direction !== -1) {
                bridge.keyReleased(direction);
                event.accepted = true;
            }
        }

        Image {
            id: viewport
            anchors.fill: parent
            source: "image://renderer/frame?t=" + bridge.frameNumber
            smooth: false
        }

        MouseArea {
            id: mouseSurface
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton | Qt.MiddleButton
            hoverEnabled: true

            onPressed: function(mouse) {
                if (mouse.button === Qt.LeftButton && (mouse.modifiers & Qt.ControlModifier)) {
                    bridge.orbitPressed(mouse.x, mouse.y);
                } else if (mouse.button === Qt.MiddleButton) {
                    bridge.panPressed(mouse.x, mouse.y);
                }
            }

            onReleased: function(mouse) {
                if (mouse.button === Qt.LeftButton) {
                    bridge.orbitReleased(mouse.x, mouse.y);
                } else if (mouse.button === Qt.MiddleButton) {
                    bridge.panReleased(mouse.x, mouse.y);
                }
            }

            onPositionChanged: function(mouse) {
                bridge.mouseMoved(mouse.x, mouse.y);
            }

            onWheel: function(wheel) {
                // Qt 每格 angleDelta.y≈120，相机以 60 为一格，除 2 保持每格 0.85 的缩放比
                bridge.scrolled(wheel.angleDelta.y / 2);
                wheel.accepted = true;
            }
        }
    }
}
