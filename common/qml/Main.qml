import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick.Controls.Material 2.15
import QtQuick.Shapes 1.15

ApplicationWindow {
    id: window
    visible: true
    width: 1024
    height: 768
    title: "PhotoMind Pro"

    // --- 1. 扁平化设计系统 (Design System) ---
    Material.theme: Material.Dark
    Material.accent: clrPrimary

    // 调色板 (Modern Dark Flat Palette)
    readonly property color clrBackground: "#121212" // 全局背景
    readonly property color clrSurface: "#1E1E2E" // 卡片/侧边栏背景
    readonly property color clrSurfaceLit: "#27273A" // 悬停/高亮背景
    readonly property color clrPrimary: "#4C6EF5" // 主题蓝
    readonly property color clrSuccess: "#00C897" // 成功绿
    readonly property color clrWarning: "#FFB84C" // 警告黄
    readonly property color clrDanger: "#FF4757" // 危险红
    readonly property color clrText: "#FFFFFF" // 主文本
    readonly property color clrTextSec: "#A0A0B0" // 次级文本

    // 字体配置
    readonly property string mainFont: "Segoe UI, Roboto, Helvetica, sans-serif"

    // 响应式判断
    readonly property bool isMobile: width < 700

    // --- 2. 根容器 ---
    background: Rectangle {
        color: clrBackground
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // [A] 桌面端侧边栏 (Sidebar)
        Rectangle {
            visible: !isMobile
            Layout.fillHeight: true
            Layout.preferredWidth: 260
            color: clrSurface

            // 侧边栏右侧分割线（极细）
            Rectangle {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 1
                color: Qt.rgba(1, 1, 1, 0.05)
            }

            ColumnLayout {
                anchors.fill: parent
                spacing: 10

                // App Logo 区
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 100

                    RowLayout {
                        anchors.centerIn: parent
                        spacing: 15
                        // Logo 图标模拟
                        Rectangle {
                            width: 40
                            height: 40
                            radius: 12
                            color: clrPrimary
                            Text {
                                anchors.centerIn: parent
                                text: "P"
                                color: "white"
                                font.bold: true
                                font.pixelSize: 24
                            }
                        }
                        Text {
                            text: "PhotoMind"
                            color: clrText
                            font.family: mainFont
                            font.pixelSize: 22
                            font.bold: true
                        }
                    }
                }

                // 菜单区
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.topMargin: 20
                    spacing: 8

                    NavButton {
                        text: "人脸录入"
                        icon: "📷"
                        isActive: swipeView.currentIndex === 0
                        onClicked: swipeView.currentIndex = 0
                    }
                    NavButton {
                        text: "数据看板"
                        icon: "📊"
                        isActive: swipeView.currentIndex === 1
                        onClicked: swipeView.currentIndex = 1
                    }
                    NavButton {
                        text: "个人中心"
                        icon: "👤"
                        isActive: swipeView.currentIndex === 2
                        onClicked: swipeView.currentIndex = 2
                    }

                    Item {
                        Layout.fillHeight: true
                    } // 弹簧占位

                    // 底部用户信息区
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 80
                        color: "transparent"

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 20
                            spacing: 10

                            Rectangle {
                                width: 36
                                height: 36
                                radius: 18
                                color: clrTextSec
                                Text {
                                    anchors.centerIn: parent
                                    text: "JS"
                                    font.pixelSize: 12
                                }
                            }
                            Column {
                                Layout.fillWidth: true
                                Text {
                                    text: "John Smith"
                                    color: clrText
                                    font.bold: true
                                    font.pixelSize: 14
                                }
                                Text {
                                    text: "Admin"
                                    color: clrTextSec
                                    font.pixelSize: 12
                                }
                            }
                            MouseArea {
                                cursorShape: Qt.PointingHandCursor
                                Layout.preferredWidth: 24
                                Layout.preferredHeight: 24
                                Text {
                                    text: "🚪"
                                    color: clrDanger
                                    anchors.centerIn: parent
                                }
                                onClicked: print("Logout")
                            }
                        }
                    }
                }
            }
        }

        // [B] 主内容区
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // 移动端 Header
            Rectangle {
                visible: isMobile
                Layout.fillWidth: true
                Layout.preferredHeight: 60
                color: clrSurface

                Text {
                    anchors.centerIn: parent
                    text: {
                        if (swipeView.currentIndex === 0)
                            return "人脸录入";
                        if (swipeView.currentIndex === 1)
                            return "数据看板";
                        return "个人中心";
                    }
                    font.family: mainFont
                    font.pixelSize: 18
                    font.bold: true
                    color: clrText
                }
            }

            // 页面容器
            SwipeView {
                id: swipeView
                Layout.fillWidth: true
                Layout.fillHeight: true
                interactive: false // 禁止滑动，强制点击切换
                clip: true

                // Page 1
                PageEnrollment {}
                // Page 2
                PageStatistics {}
                // Page 3
                PageProfile {}
            }

            // 移动端 Bottom Bar
            Rectangle {
                visible: isMobile
                Layout.fillWidth: true
                Layout.preferredHeight: 65
                color: clrSurface

                RowLayout {
                    anchors.fill: parent
                    spacing: 0
                    MobileTabButton {
                        text: "录入"
                        icon: "📷"
                        isActive: swipeView.currentIndex === 0
                        onClicked: swipeView.currentIndex = 0
                    }
                    MobileTabButton {
                        text: "统计"
                        icon: "📊"
                        isActive: swipeView.currentIndex === 1
                        onClicked: swipeView.currentIndex = 1
                    }
                    MobileTabButton {
                        text: "我的"
                        icon: "👤"
                        isActive: swipeView.currentIndex === 2
                        onClicked: swipeView.currentIndex = 2
                    }
                }
            }
        }
    }

    // --- 组件库 (Component Library) ---

    // 1. 桌面侧边栏按钮
    component NavButton: AbstractButton {
        id: btn
        property string icon: ""
        property bool isActive: false

        Layout.fillWidth: true
        Layout.preferredHeight: 50
        Layout.leftMargin: 15
        Layout.rightMargin: 15

        background: Rectangle {
            id: bg
            radius: 8
            color: btn.isActive ? clrPrimary : (btn.hovered ? clrSurfaceLit : "transparent")

            // 颜色平滑过渡
            Behavior on color {
                ColorAnimation {
                    duration: 150
                }
            }
        }

        contentItem: RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 15
            spacing: 15

            Text {
                text: btn.icon
                font.pixelSize: 18
                color: btn.isActive ? "#FFFFFF" : clrTextSec
            }
            Text {
                text: btn.text
                font.family: mainFont
                font.pixelSize: 15
                font.weight: btn.isActive ? Font.DemiBold : Font.Normal
                color: btn.isActive ? "#FFFFFF" : clrTextSec
                Layout.fillWidth: true
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: btn.clicked()
            hoverEnabled: true
            onEntered: btn.hovered = true
            onExited: btn.hovered = false
        }
    }

    // 2. 移动端底部按钮
    component MobileTabButton: AbstractButton {
        property string icon: ""
        property bool isActive: false
        Layout.fillWidth: true
        Layout.fillHeight: true

        background: Rectangle {
            color: "transparent"
        }

        contentItem: ColumnLayout {
            spacing: 4
            Text {
                text: icon
                Layout.alignment: Qt.AlignHCenter
                font.pixelSize: 22
                color: isActive ? clrPrimary : clrTextSec
                scale: isActive ? 1.1 : 1.0
                Behavior on scale {
                    NumberAnimation {
                        duration: 200
                        easing.type: Easing.OutBack
                    }
                }
            }
            Text {
                text: parent.text
                Layout.alignment: Qt.AlignHCenter
                font.pixelSize: 10
                color: isActive ? clrPrimary : clrTextSec
            }
        }
    }

    // 3. 通用卡片容器
    component FlatCard: Rectangle {
        color: clrSurface
        radius: 16
        // 模拟极其微弱的阴影，增加层次感
        layer.enabled: true
        layer.effect: ShaderEffectSource {
            // 实际项目中推荐使用 DropShadow，这里为了兼容简单处理
        }
    }

    // 4. 扁平化按钮
    component FlatButton: Button {
        id: fBtn
        property bool isPrimary: true

        contentItem: Text {
            text: fBtn.text
            color: "#FFFFFF"
            font.family: mainFont
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }

        background: Rectangle {
            radius: 8
            color: fBtn.pressed ? Qt.darker(fBtn.isPrimary ? clrPrimary : clrSurfaceLit, 1.1) : (fBtn.isPrimary ? clrPrimary : clrSurfaceLit)
            Behavior on color {
                ColorAnimation {
                    duration: 100
                }
            }
        }
    }

    // --- 页面实现 ---

    // Page 1: 人脸录入
    component PageEnrollment: Page {
        background: Rectangle {
            color: "transparent"
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: isMobile ? 15 : 40
            spacing: 20

            // 顶部提示
            Column {
                Layout.alignment: Qt.AlignHCenter
                spacing: 5
                Text {
                    text: "Face Enrollment"
                    color: clrText
                    font.pixelSize: 28
                    font.bold: true
                    visible: !isMobile
                    anchors.horizontalCenter: parent.horizontalCenter
                }
                Text {
                    text: "请保持光线充足，正对摄像头"
                    color: clrTextSec
                    font.pixelSize: 14
                    anchors.horizontalCenter: parent.horizontalCenter
                }
            }

            // 摄像头取景框
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.maximumWidth: 600
                Layout.maximumHeight: 500
                Layout.alignment: Qt.AlignHCenter
                radius: 20
                color: "black"
                clip: true

                // 模拟画面
                Image {
                    anchors.fill: parent
                    source: "" // 实际视频流
                    fillMode: Image.PreserveAspectCrop
                    opacity: 0.3
                }
                Text {
                    anchors.centerIn: parent
                    text: "Camera Feed Unavailable"
                    color: "#555"
                }

                // 扁平化扫描动画
                Rectangle {
                    id: scannerLine
                    width: parent.width
                    height: 2
                    color: clrPrimary
                    y: 0

                    // 渐变尾迹
                    Rectangle {
                        width: parent.width
                        height: 50
                        anchors.bottom: parent.top
                        gradient: Gradient {
                            GradientStop {
                                position: 0.0
                                color: "transparent"
                            }
                            GradientStop {
                                position: 1.0
                                color: Qt.rgba(76 / 255, 110 / 255, 245 / 255, 0.3)
                            }
                        }
                    }

                    SequentialAnimation {
                        running: true
                        loops: Animation.Infinite
                        NumberAnimation {
                            target: scannerLine
                            property: "y"
                            to: 500
                            duration: 2000
                            easing.type: Easing.InOutQuad
                        }
                        NumberAnimation {
                            target: scannerLine
                            property: "y"
                            to: 0
                            duration: 2000
                            easing.type: Easing.InOutQuad
                        }
                    }
                }

                // 聚焦框 (四个角)
                Item {
                    anchors.centerIn: parent
                    width: 250
                    height: 250

                    Repeater {
                        model: 4
                        Rectangle {
                            width: 30
                            height: 30
                            color: "transparent"
                            border.color: clrPrimary
                            border.width: 4
                            radius: 4

                            // 旋转每个角
                            rotation: index * 90

                            // 定位
                            x: (index === 0 || index === 3) ? 0 : parent.width - width
                            y: (index === 0 || index === 1) ? 0 : parent.height - height
                        }
                    }
                }
            }

            // 控制栏
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 30

                FlatButton {
                    text: "重置"
                    isPrimary: false
                    Layout.preferredWidth: 100
                    Layout.preferredHeight: 45
                }

                // 拍照按钮
                Rectangle {
                    width: 72
                    height: 72
                    radius: 36
                    color: "transparent"
                    border.color: clrText
                    border.width: 2

                    Rectangle {
                        width: 56
                        height: 56
                        radius: 28
                        color: clrText
                        anchors.centerIn: parent
                        scale: mouseArea.pressed ? 0.9 : 1.0
                        Behavior on scale {
                            NumberAnimation {
                                duration: 100
                            }
                        }

                        MouseArea {
                            id: mouseArea
                            anchors.fill: parent
                        }
                    }
                }

                FlatButton {
                    text: "完成"
                    Layout.preferredWidth: 100
                    Layout.preferredHeight: 45
                }
            }
        }
    }

    // Page 2: 统计
    component PageStatistics: Page {
        background: Rectangle {
            color: "transparent"
        }

        ScrollView {
            anchors.fill: parent
            contentWidth: parent.width

            ColumnLayout {
                width: parent.width
                anchors.margins: isMobile ? 15 : 40
                spacing: 20

                Text {
                    text: "Dashboard"
                    color: clrText
                    font.pixelSize: 28
                    font.bold: true
                    visible: !isMobile
                }

                // 数据卡片网格
                GridLayout {
                    Layout.fillWidth: true
                    columns: isMobile ? 1 : 3
                    columnSpacing: 20
                    rowSpacing: 20

                    Repeater {
                        model: [
                            {
                                title: "总访问量",
                                val: "1,204",
                                color: clrPrimary
                            },
                            {
                                title: "今日通行",
                                val: "86",
                                color: clrSuccess
                            },
                            {
                                title: "拦截异常",
                                val: "3",
                                color: clrDanger
                            }
                        ]
                        delegate: FlatCard {
                            Layout.fillWidth: true
                            height: 100

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 20
                                Column {
                                    Text {
                                        text: modelData.title
                                        color: clrTextSec
                                        font.pixelSize: 14
                                    }
                                    Text {
                                        text: modelData.val
                                        color: clrText
                                        font.pixelSize: 32
                                        font.bold: true
                                    }
                                }
                                Item {
                                    Layout.fillWidth: true
                                }
                                // 简单的迷你图表模拟
                                Row {
                                    spacing: 4
                                    anchors.bottom: parent.bottom
                                    Repeater {
                                        model: 5
                                        Rectangle {
                                            width: 6
                                            height: Math.random() * 20 + 10
                                            color: modelData.color
                                            radius: 3
                                            opacity: 0.6
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // 简单的手写柱状图 (扁平风格)
                FlatCard {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 250

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 20

                        Text {
                            text: "本周流量趋势"
                            color: clrText
                            font.bold: true
                            font.pixelSize: 16
                        }

                        Item {
                            Layout.fillHeight: true
                        } // spacer

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            spacing: isMobile ? 10 : 30

                            Repeater {
                                model: ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"]
                                delegate: ColumnLayout {
                                    Layout.fillHeight: true
                                    Layout.fillWidth: true
                                    spacing: 8

                                    // 柱子
                                    Rectangle {
                                        Layout.alignment: Qt.AlignBottom | Qt.AlignHCenter
                                        width: isMobile ? 8 : 20
                                        // 随机高度模拟
                                        height: parent.height * (0.3 + Math.random() * 0.6)
                                        color: clrPrimary
                                        radius: width / 2

                                        // 渐变让它看起来稍微高级一点
                                        gradient: Gradient {
                                            GradientStop {
                                                position: 0.0
                                                color: clrPrimary
                                            }
                                            GradientStop {
                                                position: 1.0
                                                color: Qt.darker(clrPrimary, 1.2)
                                            }
                                        }
                                    }
                                    // 标签
                                    Text {
                                        text: modelData
                                        color: clrTextSec
                                        font.pixelSize: 12
                                        Layout.alignment: Qt.AlignHCenter
                                    }
                                }
                            }
                        }
                    }
                }

                // 列表
                Text {
                    text: "最近记录"
                    color: clrText
                    font.bold: true
                    font.pixelSize: 16
                    Layout.topMargin: 10
                }

                Column {
                    Layout.fillWidth: true
                    spacing: 10

                    Repeater {
                        model: 5
                        delegate: FlatCard {
                            width: parent.width
                            height: 60
                            color: clrSurface

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 15
                                anchors.rightMargin: 15

                                Rectangle {
                                    width: 8
                                    height: 8
                                    radius: 4
                                    color: index === 2 ? clrDanger : clrSuccess
                                }

                                Column {
                                    Layout.leftMargin: 10
                                    Text {
                                        text: "Gate A - Entry"
                                        color: clrText
                                        font.bold: true
                                    }
                                    Text {
                                        text: "10:42 AM"
                                        color: clrTextSec
                                        font.pixelSize: 12
                                    }
                                }

                                Item {
                                    Layout.fillWidth: true
                                }

                                Text {
                                    text: index === 2 ? "拒绝访问" : "通过"
                                    color: index === 2 ? clrDanger : clrSuccess
                                    font.bold: true
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Page 3: 个人中心
    component PageProfile: Page {
        background: Rectangle {
            color: "transparent"
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: isMobile ? 15 : 40
            spacing: 20

            // 头像卡片
            FlatCard {
                Layout.fillWidth: true
                height: 150
                color: clrSurface

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 25
                    spacing: 20

                    // 头像
                    Rectangle {
                        width: 80
                        height: 80
                        radius: 40
                        color: clrSurfaceLit
                        border.color: clrPrimary
                        border.width: 2
                        Text {
                            anchors.centerIn: parent
                            text: "JS"
                            font.pixelSize: 24
                            color: clrText
                        }
                    }

                    Column {
                        Layout.fillWidth: true
                        Text {
                            text: "John Smith"
                            color: clrText
                            font.pixelSize: 24
                            font.bold: true
                        }
                        Text {
                            text: "Product Manager"
                            color: clrTextSec
                            font.pixelSize: 14
                        }

                        Row {
                            spacing: 10
                            Layout.topMargin: 5
                            Rectangle {
                                width: 60
                                height: 22
                                radius: 4
                                color: Qt.rgba(0, 200, 151, 0.2)
                                Text {
                                    anchors.centerIn: parent
                                    text: "ACTIVE"
                                    color: clrSuccess
                                    font.pixelSize: 10
                                    font.bold: true
                                }
                            }
                        }
                    }
                }
            }

            // 设置表单区
            FlatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 25
                    spacing: 24

                    Text {
                        text: "Account Settings"
                        color: clrText
                        font.bold: true
                        font.pixelSize: 16
                    }

                    // 扁平化输入框组件
                    Repeater {
                        model: ["Full Name", "Email Address", "Department"]
                        delegate: ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Text {
                                text: modelData
                                color: clrTextSec
                                font.pixelSize: 12
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                height: 45
                                color: clrBackground
                                radius: 8
                                border.color: clrSurfaceLit
                                TextInput {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    text: index === 0 ? "John Smith" : (index === 1 ? "john.smith@company.com" : "R&D")
                                    color: clrText
                                    verticalAlignment: Text.AlignVCenter
                                    font.pixelSize: 14
                                    clip: true
                                }
                            }
                        }
                    }

                    Item {
                        Layout.fillHeight: true
                    }

                    FlatButton {
                        text: "Save Changes"
                        Layout.fillWidth: true
                        Layout.preferredHeight: 50
                    }
                }
            }
        }
    }
}
