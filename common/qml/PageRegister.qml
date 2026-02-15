import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    background: Rectangle { color: "#1E1E1E" } // 深色背景

    ColumnLayout {
        anchors.centerIn: parent
        Text {
            text: "人员录入页面"
            color: "white"
            font.pixelSize: 24
            Layout.alignment: Qt.AlignHCenter
        }
        Button {
            text: "开始录入"
            Layout.alignment: Qt.AlignHCenter
        }
    }
}