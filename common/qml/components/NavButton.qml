import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    // --- 公开属性 ---
    property string icon: "?"
    property string label: "Menu"
    property bool isActive: false
    property bool isExpanded: false
    
    // --- 信号 (让 Main.qml 去处理逻辑) ---
    signal clicked()
    signal hovered()
    signal exited()

    Layout.fillWidth: true
    Layout.preferredHeight: 50
    color: isActive ? "#3E3E3E" : "transparent" // 选中高亮

    // Hover 时的白色微光背景
    Rectangle {
        anchors.fill: parent
        color: "white"
        opacity: btnMouse.containsMouse ? 0.05 : 0
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 18 
        spacing: 20

        // 图标
        Text {
            text: root.icon
            color: root.isActive ? "#00FF00" : "#CCC"
            font.pixelSize: 22
            Layout.preferredWidth: 24
            horizontalAlignment: Text.AlignHCenter
        }

        // 文字 (带动画)
        Text {
            text: root.label
            color: "white"
            font.pixelSize: 15
            opacity: root.isExpanded ? 1 : 0
            visible: opacity > 0
            Layout.fillWidth: true
            // 文字淡入淡出更丝滑
            Behavior on opacity { NumberAnimation { duration: 200 } }
        }
    }

    MouseArea {
        id: btnMouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        
        onClicked: root.clicked()
        onEntered: root.hovered()
        onExited: root.exited()
    }
}