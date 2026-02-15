import QtQuick
import QtQuick.Controls

Page {
    background: Rectangle { color: "lightblue" }
    Button {
        text: "<- 返回"
        anchors.centerIn: parent
        // 弹出当前页面，回到上一页
        onClicked: stack.pop()
    }
}