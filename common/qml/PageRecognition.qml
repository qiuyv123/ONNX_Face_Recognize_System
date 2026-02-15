import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

ScrollView {
    anchors.fill: parent
    
    ColumnLayout {
        width: parent.width
        spacing: 30

        // 1. 标题
        Label {
            text: "Buttons"
            font.pixelSize: 32
            font.bold: true
        }

        // 2. 交互式预览区 (Playground)
        Frame {
            Layout.fillWidth: true
            background: Rectangle { 
                color: "white" 
                border.color: "#e0e0e0"
                radius: 4
            }
            
            ColumnLayout {
                spacing: 20
                
                Label { text: "Interactive Demo"; font.bold: true }

                RowLayout {
                    spacing: 20
                    Button { text: "Text Button"; flat: true }
                    Button { text: "Outlined Button"; highlighted: true }
                    Button { 
                        text: "Contained Button" 
                        background: Rectangle { color: "#6200ee"; radius: 4 }
                        contentItem: Text { text: parent.text; color: "white"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    }
                }
            }
        }

        // 3. 属性说明文档
        ColumnLayout {
            spacing: 10
            Label { text: "Usage"; font.pixelSize: 24; font.bold: true }
            
            Text {
                text: "Buttons allow users to take actions, and make choices, with a single tap."
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
                color: "#555"
            }
            
            // 模拟代码块
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 60
                color: "#2d2d2d"
                radius: 4
                Text {
                    anchors.centerIn: parent
                    text: 'Button { text: "Click Me"; onClicked: console.log("Clicked") }'
                    color: "#f8f8f2"
                    font.family: "Courier New"
                }
            }
        }
    }
}