import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    property string currentCameraId: ""
    property var cameraList: []

    width: 200
    height: 40

    signal cameraChanged(string newCameraId)

    property bool __expanded: false

    MouseArea {
        anchors.fill: parent
        z: -1
        enabled: __expanded
        onClicked: __expanded = false
    }

    Rectangle {
        id: selectorButton
        anchors.fill: parent
        color: __expanded ? "#444" : "#333"
        border.color: "#555"
        border.width: 1
        radius: 6

        MouseArea {
            anchors.fill: parent
            onClicked: __expanded = !__expanded
        }

        RowLayout {
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            Rectangle {
                width: 8
                height: 8
                radius: 4
                color: __currentCameraActive ? "#4CAF50" : "#999"
                visible: currentCameraId !== ""
            }

            Text {
                text: currentCameraId === "" ? "请选择摄像机" :
                      `${currentCameraId} · ${__currentCameraName}`
                color: "white"
                font.pixelSize: 14
                elide: Text.ElideRight
                width: parent.width - 30
            }
        }

        Text {
            id: arrowIcon
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: "▼"
            color: "#AAA"
            font.pixelSize: 12
            rotation: __expanded ? 180 : 0
            Behavior on rotation {
                NumberAnimation { duration: 150; easing.type: Easing.OutQuad }
            }
        }
    }

    Rectangle {
        id: dropdownList
        x: 0
        y: selectorButton.height + 4
        width: selectorButton.width
        height: __expanded ? contentColumn.height + 10 : 0
        color: "#2A2A2A"
        border.color: "#555"
        border.width: 1
        radius: 6
        visible: __expanded

        Column {
            id: contentColumn
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 5
            spacing: 2

            Repeater {
                model: cameraList

                Rectangle {
                    width: parent.width
                    height: 36
                    color: {
                        if (modelData.id === currentCameraId) return "#3A7BD5"
                        if (mouseArea.containsMouse) return "#444"
                        return "transparent"
                    }
                    radius: 4

                    MouseArea {
                        id: mouseArea
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            currentCameraId = modelData.id
                            __expanded = false
                            cameraChanged(modelData.id)
                        }
                    }

                    Column {
                        anchors.left: parent.left
                        anchors.leftMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 2

                        Text {
                            text: `${modelData.id} · ${modelData.name}`
                            color: modelData.id === currentCameraId ? "white" : "#DDD"
                            font.pixelSize: 13
                            font.bold: modelData.id === currentCameraId
                        }
                        Text {
                            text: modelData.location
                            color: "#888"
                            font.pixelSize: 11
                        }
                    }

                    Rectangle {
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        width: 6
                        height: 6
                        radius: 3
                        color: modelData.active ? "#4CAF50" : "#666"
                    }
                }
            }

            Text {
                text: cameraList.length === 0 ? "暂无可用摄像机" : ""
                color: "#666"
                font.pixelSize: 12
                anchors.horizontalCenter: parent.horizontalCenter
                visible: cameraList.length === 0
            }
        }

        Behavior on height {
            NumberAnimation {
                duration: 200
                easing.type: Easing.OutQuad
            }
        }
    }

    property string __currentCameraName: {
        var cam = cameraList.find(function(c) { return c.id === currentCameraId })
        return cam ? cam.name : ""
    }

    property bool __currentCameraActive: {
        var cam = cameraList.find(function(c) { return c.id === currentCameraId })
        return cam ? cam.active : false
    }
}
