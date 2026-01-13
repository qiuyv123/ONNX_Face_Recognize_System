import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick.Controls.Material 2.15

ApplicationWindow {
    id: window
    visible: true
    width: 1024
    height: 768
    title: "PhotoMind Client UI"

    // --- 1. 视觉风格定义 (Visual Identity) ---
    Material.theme: Material.Dark
    Material.accent: clrPrimary
    Material.background: clrBackground

    readonly property color clrBackground: "#121212"
    readonly property color clrSurface: "#1E1E2E"
    readonly property color clrPrimary: "#4C6EF5" // 科技蓝
    readonly property color clrAccent: "#00C897" // 青绿色
    readonly property color clrError: "#FF4757" // 珊瑚红
    readonly property color clrText: "#FFFFFF"
    readonly property color clrTextSec: "#AAAAAA"

    // --- 2. 响应式逻辑 (Responsive Logic) ---
    // 判断是否为竖屏模式 (移动端)
    readonly property bool isMobile: width < height || width < 600

    // --- 3. 整体布局结构 (Layout Structure) ---
    background: Rectangle {
        color: clrBackground
    }

    component SectionHeader: Text {
        color: clrPrimary
        font.bold: true
        font.pixelSize: 14
    }

    // 主容器
    RowLayout {
        anchors.fill: parent
        spacing: 0

        // [A] 桌面端左侧导航栏 (仅在非移动端显示)
        Rectangle {
            visible: !isMobile
            Layout.fillHeight: true
            Layout.preferredWidth: 250
            color: clrSurface

            ColumnLayout {
                anchors.fill: parent
                spacing: 20

                // Logo区域
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 80
                    color: "transparent"
                    Text {
                        anchors.centerIn: parent
                        text: "PhotoMind"
                        font.pixelSize: 24
                        font.bold: true
                        color: clrPrimary
                    }
                }

                // 导航按钮组
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.alignment: Qt.AlignTop
                    spacing: 5

                    NavButton {
                        text: "人脸录入"
                        iconText: "📷"
                        checked: swipeView.currentIndex === 0
                        onClicked: swipeView.currentIndex = 0
                    }
                    NavButton {
                        text: "进出统计"
                        iconText: "📊"
                        checked: swipeView.currentIndex === 1
                        onClicked: swipeView.currentIndex = 1
                    }
                    NavButton {
                        text: "个人账户"
                        iconText: "👤"
                        checked: swipeView.currentIndex === 2
                        onClicked: swipeView.currentIndex = 2
                    }

                    Item {
                        Layout.fillHeight: true
                    } // 占位符，把底部按钮顶下去

                    NavButton {
                        text: "退出登录"
                        iconText: "🚪"
                        textColor: clrError
                        onClicked: console.log("Logout")
                    }
                }
            }
        }

        // [B] 右侧/主内容区域
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // 顶部 Header
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 60
                color: clrSurface
                visible: !isMobile // 手机端通常省略复杂的Header以节省空间，或简化显示

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 15
                    Text {
                        text: swipeView.currentItem.title
                        color: clrText
                        font.pixelSize: 18
                        font.bold: true
                        Layout.fillWidth: true
                    }
                    Rectangle {
                        width: 32
                        height: 32
                        radius: 16
                        color: "gray"
                        Text {
                            anchors.centerIn: parent
                            text: "User"
                        }
                    }
                }
            }

            // 页面切换容器
            SwipeView {
                id: swipeView
                Layout.fillWidth: true
                Layout.fillHeight: true
                interactive: false // 禁止滑动切换，强制使用按钮
                clip: true

                // 页面 1: 人脸录入
                PageEnrollment {}

                // 页面 2: 进出统计
                PageStatistics {}

                // 页面 3: 个人账户
                PageProfile {}
            }

            // [C] 移动端底部导航栏 (仅在移动端显示)
            TabBar {
                visible: isMobile
                Layout.fillWidth: true
                Layout.preferredHeight: 60
                background: Rectangle {
                    color: clrSurface
                }
                currentIndex: swipeView.currentIndex

                TabButton {
                    text: "录入"
                    display: AbstractButton.TextUnderIcon
                    icon.color: checked ? clrPrimary : clrTextSec
                    // 这里没有实际Icon资源，用文字模拟
                    contentItem: Column {
                        Text {
                            text: "📷"
                            anchors.horizontalCenter: parent.horizontalCenter
                            font.pixelSize: 20
                        }
                        Text {
                            text: "录入"
                            anchors.horizontalCenter: parent.horizontalCenter
                            color: parent.checked ? clrPrimary : clrTextSec
                        }
                    }
                    onClicked: swipeView.currentIndex = 0
                }
                TabButton {
                    text: "统计"
                    contentItem: Column {
                        Text {
                            text: "📊"
                            anchors.horizontalCenter: parent.horizontalCenter
                            font.pixelSize: 20
                        }
                        Text {
                            text: "统计"
                            anchors.horizontalCenter: parent.horizontalCenter
                            color: parent.checked ? clrPrimary : clrTextSec
                        }
                    }
                    onClicked: swipeView.currentIndex = 1
                }
                TabButton {
                    text: "我的"
                    contentItem: Column {
                        Text {
                            text: "👤"
                            anchors.horizontalCenter: parent.horizontalCenter
                            font.pixelSize: 20
                        }
                        Text {
                            text: "我的"
                            anchors.horizontalCenter: parent.horizontalCenter
                            color: parent.checked ? clrPrimary : clrTextSec
                        }
                    }
                    onClicked: swipeView.currentIndex = 2
                }
            }
        }
    }

    // --- 自定义组件定义 ---

    // 导航按钮组件
    component NavButton: AbstractButton {
        id: control
        property string iconText: ""
        property color textColor: clrTextSec
        Layout.fillWidth: true
        Layout.preferredHeight: 50

        background: Rectangle {
            color: control.checked ? Qt.rgba(76 / 255, 110 / 255, 245 / 255, 0.1) : "transparent"
            Rectangle {
                width: 4
                height: parent.height
                color: clrPrimary
                visible: control.checked
            }
        }

        contentItem: RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 20
            Text {
                text: control.iconText
                font.pixelSize: 18
            }
            Text {
                text: control.text
                color: control.checked ? clrPrimary : control.textColor
                font.pixelSize: 16
                font.bold: control.checked
            }
        }
    }

    // ---------------------------------------------------------
    // 模块一：人脸录入 (PageEnrollment)
    // ---------------------------------------------------------
    component PageEnrollment: Page {
        title: "人脸信息录入"
        background: Rectangle {
            color: clrBackground
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 20
            spacing: 20

            // 步骤条
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 10
                Repeater {
                    model: ["准备", "正视", "侧视", "完成"]
                    delegate: Row {
                        spacing: 5
                        Rectangle {
                            width: 24
                            height: 24
                            radius: 12
                            color: index === 1 ? clrPrimary : "#333" // 假设在第2步
                            Text {
                                anchors.centerIn: parent
                                text: index + 1
                                color: "white"
                            }
                        }
                        Text {
                            text: modelData
                            color: index === 1 ? "white" : "gray"
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        Rectangle {
                            width: 30
                            height: 1
                            color: "#333"
                            visible: index < 3
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }
                }
            }

            // 摄像头预览区 (模拟)
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.maximumWidth: 600
                Layout.alignment: Qt.AlignHCenter
                color: "#000"
                radius: 12
                border.color: "#333"
                clip: true

                // 模拟摄像头画面
                Text {
                    anchors.centerIn: parent
                    text: "Camera Feed Simulation"
                    color: "#444"
                }

                // 引导遮罩层 (Overlay)
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width * 0.6
                    height: parent.height * 0.7
                    color: "transparent"
                    border.color: clrPrimary // 状态指示环
                    border.width: 2
                    radius: width / 2

                    // 扫描动画
                    Rectangle {
                        width: parent.width
                        height: 4
                        color: clrPrimary
                        opacity: 0.5
                        y: 0
                        SequentialAnimation on y {
                            loops: Animation.Infinite
                            NumberAnimation {
                                to: parent.height
                                duration: 1500
                                easing.type: Easing.InOutQuad
                            }
                            NumberAnimation {
                                to: 0
                                duration: 1500
                                easing.type: Easing.InOutQuad
                            }
                        }
                    }
                }

                // 实时反馈文本
                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 20
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 200
                    height: 40
                    color: "#80000000"
                    radius: 20
                    Text {
                        anchors.centerIn: parent
                        text: "请正视摄像头"
                        color: "white"
                    }
                }
            }

            // 操作区
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 40

                Button {
                    text: "取消"
                    flat: true
                    contentItem: Text {
                        text: "取消"
                        color: "gray"
                        horizontalAlignment: Text.AlignHCenter
                    }
                }

                // 抓拍按钮
                Rectangle {
                    width: 70
                    height: 70
                    radius: 35
                    color: "transparent"
                    border.color: "white"
                    border.width: 4

                    Rectangle {
                        width: 54
                        height: 54
                        radius: 27
                        anchors.centerIn: parent
                        color: "white"

                        MouseArea {
                            anchors.fill: parent
                            onPressed: parent.scale = 0.9
                            onReleased: parent.scale = 1.0
                            onClicked: console.log("Snap!")
                        }
                    }
                }

                Button {
                    text: "切换相机"
                    flat: true
                    contentItem: Text {
                        text: "切换"
                        color: "white"
                        horizontalAlignment: Text.AlignHCenter
                    }
                }
            }
        }
    }

    // ---------------------------------------------------------
    // 模块二：进出统计 (PageStatistics)
    // ---------------------------------------------------------
    component PageStatistics: Page {
        title: "进出统计记录"
        background: Rectangle {
            color: clrBackground
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 20
            spacing: 15

            // 摘要卡片区 (响应式 Grid)
            GridLayout {
                Layout.fillWidth: true
                columns: isMobile ? 1 : 3
                rowSpacing: 10
                columnSpacing: 10

                Repeater {
                    model: [
                        {
                            title: "本月通行",
                            val: "42",
                            icon: "⬆",
                            col: clrAccent
                        },
                        {
                            title: "今日通行",
                            val: "12",
                            icon: "➡",
                            col: clrPrimary
                        },
                        {
                            title: "异常记录",
                            val: "0",
                            icon: "!",
                            col: clrError
                        }
                    ]
                    delegate: Rectangle {
                        Layout.fillWidth: true
                        height: 80
                        color: clrSurface
                        radius: 8
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 15
                            Column {
                                Text {
                                    text: modelData.title
                                    color: clrTextSec
                                    font.pixelSize: 12
                                }
                                Text {
                                    text: modelData.val
                                    color: clrText
                                    font.pixelSize: 24
                                    font.bold: true
                                }
                            }
                            Item {
                                Layout.fillWidth: true
                            }
                            Text {
                                text: modelData.icon
                                color: modelData.col
                                font.pixelSize: 24
                            }
                        }
                    }
                }
            }

            // 筛选工具栏
            RowLayout {
                Layout.fillWidth: true
                ComboBox {
                    model: ["最近30天", "最近7天"]
                    Layout.preferredWidth: 120
                }
                ComboBox {
                    model: ["全部状态", "成功", "失败"]
                    Layout.preferredWidth: 120
                }
                Item {
                    Layout.fillWidth: true
                } // 弹簧
                Button {
                    text: "导出"
                    highlighted: true
                    Material.background: clrPrimary
                }
            }

            // 数据表格 (ListView 模拟)
            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: 15 // 模拟15条数据
                spacing: 2

                delegate: Rectangle {
                    width: parent.width
                    height: 60
                    color: clrSurface
                    radius: 4

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10

                        // 状态条
                        Rectangle {
                            width: 4
                            height: 40
                            color: index === 2 ? clrError : clrAccent
                            radius: 2
                        }

                        Column {
                            Layout.preferredWidth: isMobile ? 100 : 150
                            Text {
                                text: "2025-12-05 08:30"
                                color: clrText
                                font.pixelSize: 14
                            }
                            Text {
                                text: "公司正门"
                                color: clrTextSec
                                font.pixelSize: 12
                            }
                        }

                        Item {
                            Layout.fillWidth: true
                        }

                        Text {
                            text: index === 2 ? "活体检测失败" : "通过"
                            color: index === 2 ? clrError : clrAccent
                            visible: !isMobile
                        }

                        // 快照缩略图
                        Rectangle {
                            width: 40
                            height: 40
                            color: "#333"
                            radius: 4
                            Text {
                                anchors.centerIn: parent
                                text: "图"
                                color: "gray"
                            }
                        }
                    }
                }
            }
        }
    }

    // ---------------------------------------------------------
    // 模块三：个人账户 (PageProfile)
    // ---------------------------------------------------------
    component PageProfile: Page {
        title: "个人账户中心"
        background: Rectangle {
            color: clrBackground
        }

        ScrollView {
            anchors.fill: parent
            contentWidth: parent.width

            ColumnLayout {
                width: parent.width
                anchors.margins: 20
                spacing: 20

                // 响应式布局
                GridLayout {
                    Layout.fillWidth: true
                    columns: isMobile ? 1 : 2
                    columnSpacing: 20
                    rowSpacing: 20

                    // 左侧：资料卡
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 350
                        Layout.alignment: Qt.AlignTop
                        color: clrSurface
                        radius: 12

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 20
                            spacing: 10

                            Rectangle {
                                Layout.alignment: Qt.AlignHCenter
                                width: 120
                                height: 120
                                radius: 60
                                color: "#333"
                                border.color: clrPrimary
                                border.width: 2
                                Text {
                                    anchors.centerIn: parent
                                    text: "底库照片"
                                    color: "gray"
                                }
                            }

                            Text {
                                text: "张三 (Zhang San)"
                                color: clrText
                                font.pixelSize: 22
                                font.bold: true
                                Layout.alignment: Qt.AlignHCenter
                            }
                            Text {
                                text: "ID: 9527 | 研发部"
                                color: clrTextSec
                                Layout.alignment: Qt.AlignHCenter
                            }

                            Rectangle {
                                Layout.alignment: Qt.AlignHCenter
                                width: 80
                                height: 24
                                radius: 4
                                color: Qt.rgba(0, 200, 151, 0.2)
                                Text {
                                    anchors.centerIn: parent
                                    text: "已激活"
                                    color: clrAccent
                                    font.pixelSize: 12
                                }
                            }

                            Item {
                                Layout.fillHeight: true
                            }

                            Button {
                                text: "重新录入人脸"
                                Layout.fillWidth: true
                                highlighted: true
                                Material.background: clrPrimary
                                onClicked: swipeView.currentIndex = 0
                            }
                        }
                    }

                    // 右侧：设置表单
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        spacing: 15

                        // 1. 基本信息
                        Rectangle {
                            Layout.fillWidth: true
                            height: 200
                            color: clrSurface
                            radius: 12
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 20
                                // 这里直接使用外层定义的 SectionHeader
                                SectionHeader {
                                    text: "基本信息"
                                }
                                TextField {
                                    placeholderText: "姓名"
                                    text: "张三"
                                    Layout.fillWidth: true
                                }
                                TextField {
                                    placeholderText: "手机号"
                                    text: "138****1234"
                                    Layout.fillWidth: true
                                }
                            }
                        }

                        // 2. 安全设置
                        Rectangle {
                            Layout.fillWidth: true
                            height: 200
                            color: clrSurface
                            radius: 12
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 20
                                SectionHeader {
                                    text: "安全设置"
                                }
                                RowLayout {
                                    Text {
                                        text: "双重验证 (MFA)"
                                        color: clrText
                                        Layout.fillWidth: true
                                    }
                                    Switch {
                                        checked: false
                                    }
                                }
                                RowLayout {
                                    Text {
                                        text: "通行语音提示"
                                        color: clrText
                                        Layout.fillWidth: true
                                    }
                                    Switch {
                                        checked: true
                                    }
                                }
                            }
                        }

                        Button {
                            text: "退出登录"
                            Layout.fillWidth: true
                            Material.background: clrError
                            Material.foreground: "white"
                        }
                    }
                }
            }
        }
    }
}
