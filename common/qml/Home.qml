import QtQuick 2.15
import QtQuick.Controls 2.15

// 页面根节点通常是一个 Item 或 ScrollView
ScrollView {
    width: parent.width
    height: parent.height
    contentWidth: contentCol.width

    Column {
        id: contentCol
        width: parent.width
        spacing: 20

        Label {
            text: "Welcome to Material Components"
            font.pixelSize: 32
            font.bold: true
        }

        Label {
            text: "Select a component from the sidebar to view its documentation and demo."
            color: "#666"
            font.pixelSize: 16
        }
    }
}