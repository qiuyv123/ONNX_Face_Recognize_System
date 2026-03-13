import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

ApplicationWindow {
    id: window
    visible: true
    width: 1366
    height: 768
    title: "Face Reco System"
    color: "#1E1E1E"



         property var cameraListFromBackend: [
        {id: "CAM-001", name: "大门摄像头", location: "东门入口", active: true},
        {id: "CAM-002", name: "大厅摄像头", location: "一楼大厅", active: false},
        {id: "CAM-003", name: "停车场摄像头", location: "地下B1", active: true}
    ]
    

    property string selectedCameraId: "CAM-001"


    // --- 1. 页面内容区 ---
    StackView {
        id: contentStack
        anchors.fill: parent
        anchors.leftMargin: navBar.width 
        initialItem: pageFaceDetect
        
        replaceEnter: Transition { PropertyAnimation { property: "opacity"; from: 0; to: 1; duration: 200 } }
        replaceExit: Transition { PropertyAnimation { property: "opacity"; from: 1; to: 0; duration: 200 } }
    }

    // --- 2. 侧边栏 ---
    Rectangle {
        id: navBar
        height: parent.height
        color: "#2D2D2D"
        z: 100
        property bool isExpanded: false

        width: isExpanded ? 220 : 64
        Behavior on width { NumberAnimation { duration: 300; easing.type: Easing.OutQuint } }

        Rectangle { width: 1; height: parent.height; anchors.right: parent.right; color: "black"; opacity: 0.5 }

        Timer { id: closeTimer; interval: 300; onTriggered: navBar.isExpanded = false }
        Timer {id:openTimer;interval:500;onTriggered: navBar.isExpanded=true }
        MouseArea {
            id: navMouseArea
            anchors.fill: parent
            hoverEnabled: true
            onEntered: { openTimer.start()}
            onExited: { closeTimer.start() }
        }

        ColumnLayout {
            anchors.fill: parent; anchors.topMargin: 20; spacing: 5

            // 封装导航按钮逻辑，减少重复代码
            component MyNavButton: NavButton {
                isExpanded: navBar.isExpanded
                onHovered: closeTimer.stop()
                onExited: if (!navMouseArea.containsMouse) closeTimer.start()
            }

            MyNavButton { icon: "📷"; label: "人脸检测"; isActive: contentStack.currentItem === pageFaceDetect; onClicked: contentStack.replace(pageFaceDetect) }
            MyNavButton { icon: "📊"; label: "历史记录"; isActive: contentStack.currentItem === pageHistory; onClicked: contentStack.replace(pageHistory) }
            MyNavButton { icon: "💻"; label: "系统日志"; isActive: contentStack.currentItem === pageLogs; onClicked: contentStack.replace(pageLogs) }
            MyNavButton { icon: "👤"; label: "人脸录入"; isActive: contentStack.currentItem === pageEntry; onClicked: contentStack.replace(pageEntry) }
            MyNavButton { icon: "📷"; label: "视频推理"; isActive: contentStack.currentItem === videopageEntry; onClicked: contentStack.replace(videopageEntry) }

            Item { Layout.fillHeight: true } 
        }
    }

    // =========================================================
    // 页面定义
    // =========================================================

    // 1. 人脸检测
    Component {
        id: pageFaceDetect
        Item {

             Selector {
        id: cameraSelector
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 20
        
      
        currentCameraId: selectedCameraId  // 双向绑定当前选中
        cameraList: cameraListFromBackend   // 绑定摄像机列表
        
        // ★ 监听选择变化（调用C++切换接口）
        onCameraChanged: function(newCameraId) {
            // 1. 更新本地状态
            selectedCameraId = newCameraId
            
            // 2. 调用C++后端切换摄像机（核心！）
            if (typeof backend !== "undefined") {
                backend.switchCamera(newCameraId)  // ← C++ Q_INVOKABLE 函数
            }
            
            // 3. 可选：显示切换提示
            toast.show(`已切换到 ${newCameraId}`, "info")
        }
    }
    
            Connections {
                target: backend
                function onFrameReady() { liveView.source = "image://live/frame_" + Math.random() }
            }
            ColumnLayout {
                anchors.centerIn: parent
                spacing: 20
                Text 
                { text: "📷 实时监控"; color: "white"; font.pixelSize: 24; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                
                Text {
    text: "当前识别: " + backend.userName + " (ID: " + backend.userId + ")"
    color: "white"
    font.pixelSize: 24
    font.bold: true
    
    // 关键代码：固定到右上角
    anchors.top: parent.down
    anchors.right: parent.right
    
    // 添加一点边距，这样不会贴着屏幕边缘太死板
    anchors.topMargin: 20
    anchors.rightMargin: 20
}

                Rectangle {
                    width: 640; height: 480; color: "black"; border.color: "lime"
                    Image { id: liveView; anchors.fill: parent; fillMode: Image.PreserveAspectFit; cache: false }
                }
                RowLayout {
                 Layout.alignment: Qt.AlignHCenter  // 整行居中对齐
                spacing: 20 
                Button { text: "启动系统"; Layout.alignment: Qt.AlignHCenter; onClicked: backend.startCamera() }

                Button { text: "停止系统"; Layout.alignment: Qt.AlignHCenter; onClicked: backend.stopReco() }

                Button { text: "进行识别"; Layout.alignment: Qt.AlignHCenter; onClicked: backend.Compareface()}
                }
            }
        }

        
    }

    // 2. 历史记录 (修复版)
    Component {
        id: pageHistory
        Item {
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 40; spacing: 20

                Text { text: "历史识别记录 (History)"; color: "white"; font.pixelSize: 24; font.bold: true }

                // --- 修复点 1：定义 HeaderCell ---
                component HeaderCell: Rectangle {
                    property alias text: headertxt.text
                    property int w: 100
                    Layout.preferredWidth: w; Layout.fillWidth: true; height: 40; color: "#333"
                    Text { id: headertxt; color: "#AAA"; anchors.centerIn: parent; font.bold: true }
                }

                // --- 修复点 2：修复 DataCell，暴露 font 属性 ---
                component DataCell: Item {
                   
                    property color textColor: "white"
                    
                    Layout.fillWidth: true; Layout.fillHeight: true
                    Text { id: datatxt; color: parent.textColor; anchors.centerIn: parent; font.pixelSize: 14 }

                     property alias text: datatxt.text
                    // 【关键修复】把 Text 的 font 属性暴露给外部，否则外部调用 font.bold 会报错
                    property alias font: datatxt.font 
                }

                RowLayout {
                    Layout.fillWidth: true; spacing: 0
                    HeaderCell { text: "时间"; w: 100 }
                    HeaderCell { text: "摄像头 ID"; w: 100 }
                    HeaderCell { text: "地点"; w: 130 }
                    HeaderCell { text: "人物姓名"; w: 100 }
                    HeaderCell { text: "识别状态"; w: 100 }
                    HeaderCell { text: "置信度"; w: 100 }
                }

                ListView {
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true; spacing: 5
                    
                    model: ListModel {
                       id : historyModel
                    }

                    delegate: Rectangle {
                        width: ListView.view.width; height: 50; color: "#252525"; radius: 4
                        Rectangle { anchors.fill: parent; color: "white"; opacity: 0.05; visible: mouseArea.containsMouse }
                        MouseArea { id: mouseArea; anchors.fill: parent; hoverEnabled: true }

                        RowLayout {
                            anchors.fill: parent; spacing: 0
                            
                            DataCell { text: model.time; textColor: "#CCC" }
                            DataCell { text: model.camId }
                            DataCell { text: model.loc }
                            // 现在的 DataCell 已经有 font 属性了，这行代码不会再报错了！
                            DataCell { text: model.name; textColor: "white"; font.bold: true } 
                            
                            Item {
                                Layout.fillWidth: true; Layout.fillHeight: true
                                Rectangle {
                                    width: 100; height: 26; anchors.centerIn: parent; radius: 13
                                    color: model.status === "Access Granted" ? "#1B5E20" : "#B71C1C"
                                    Text { anchors.centerIn: parent; text: model.status === "Access Granted" ? "通过" : "拒绝"; color: "white"; font.pixelSize: 12 }
                                }
                            }
                            DataCell { text: model.score; textColor: "#888" }
                        }
                    }
                }

                Connections {
        target: backend // 绑定你在 main.cpp 里注册的那个 C++ 对象

    function onFaceRecognized(time, camId, loc, name, status, score) {
        
        // 关键动作：把收到的数据动态追加到 ListModel 中
        historyModel.append({
            "time": time,
            "camId": camId,
            "loc": loc,
            "name": name,
            "status": status,
            "score": score
        })

        // 可选：如果列表太长，你可以控制最多显示 100 条
        if (historyModel.count > 100) {
            historyModel.remove(0, 1) 
        }
    }
}
            }
        }
    }

    // 3. 系统日志
    Component {
        id: pageLogs
        Item {
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 40; spacing: 10
                Text { text: "💻 系统运行日志"; color: "white"; font.pixelSize: 24; font.bold: true }
                Rectangle {
                    Layout.fillWidth: true; Layout.fillHeight: true; color: "#000"; border.color: "#333"; radius: 4
                    ListView {
                        anchors.fill: parent; anchors.margins: 10; clip: true
                        model: ListModel {
                            ListElement { time: "[10:00:01]"; level: "INFO"; msg: "System init..." }
                            ListElement { time: "[10:00:05]"; level: "WARN"; msg: "Camera latency high." }
                        }
                        delegate: Text {
                            text: model.time + " " + model.level + " " + model.msg
                            color: model.level === "INFO" ? "#55FF55" : "yellow"
                            font.family: "Consolas"; font.pixelSize: 13
                        }
                    }
                }
            }
        }
    }



    Dialog {
    id: userInfoDialog
    title: "录入人脸信息"
    anchors.centerIn: parent
    modal: true // 模态窗口，必须处理完才能点其他地方
    standardButtons: Dialog.Ok | Dialog.Cancel

    // 对话框内容布局
    ColumnLayout {
        spacing: 10

        TextField {
            id: idInput
            placeholderText: "请输入用户ID (数字)"
            // 限制只能输入数字
            validator: RegularExpressionValidator { regularExpression: /[0-9]+/ } 
            Layout.fillWidth: true
        }

        TextField {
            id: nameInput
            placeholderText: "请输入用户名(英文)"
            Layout.fillWidth: true
        }
    }

    // 2. 当用户点击“确定 (Ok)”时的逻辑
    onAccepted: {
        if (idInput.text === "" || nameInput.text === "") {
            console.log("ID或用户名不能为空！");
            return;
        }
        
        // 调用 C++ 函数，传入输入框的值
        // parseInt() 用于将字符串转为整数
        backend.Uploadface(parseInt(idInput.text), nameInput.text);
        
        // 清空输入框，方便下次录入
        idInput.text = "";
        nameInput.text = "";
    }
}
    // 4. 录入页面
    Component {
        id: pageEntry
       Item{
       Connections{}


        Selector {
        id: cameraSelector
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 20
        
        // 绑定数据
        currentCameraId: selectedCameraId  // 双向绑定当前选中
        cameraList: cameraListFromBackend   // 绑定摄像机列表
        
        // 监听选择变化
        onCameraChanged: function(newCameraId) {
            // 1. 更新本地状态
            selectedCameraId = newCameraId
            
            // 2. 调用C++后端切换摄像机
            if (typeof backend !== "undefined") {
                backend.switchCamera(newCameraId)  // C++ Q_INVOKABLE 函数
            }
            
            // 3. 可选：显示切换提示
            toast.show(`已切换到 ${newCameraId}`, "info")
        }
    }

       ColumnLayout{
        anchors.centerIn:parent
        spacing: 20
        Text {text:"人脸录入";color: "white"; font.pixelSize: 24;font.bold: true;Layout.alignment: Qt.AlignHCenter}
       Rectangle {
                    width: 640; height: 480; color: "black"; border.color: "lime"
                    Image { id: liveView; anchors.fill: parent; fillMode: Image.PreserveAspectFit; cache: false }

                      Connections {
                target: backend
                function oncameraReady() { liveView.source = "image://live/frame_" + Math.random() }
            }
                }
     
      RowLayout {
        Layout.alignment: Qt.AlignHCenter  // 整行居中对齐
        spacing: 20  // 两个按钮之间的间距
        
        Button { 
            text: "启动识别"
            onClicked: backend.startnormalCamera()
        }
        Button { 
            text: "停止识别"
            onClicked: backend.stopCamera()
        }
       Button {
    id: uploadBtn
    text: "录入人脸"
    enabled: true // 初始启用

    onClicked: {
        enabled = false; // 点击后立刻禁用
        userInfoDialog.open();; 
        
        busyTimer.start(); 
    }
}

Timer {
    id: busyTimer
    interval: 3000 // 假设上传耗时3秒，或者根据实际逻辑调整
    onTriggered: uploadBtn.enabled = true
}
    }
       }
       }
    }

    Component {
        id: videopageEntry
       Item{
       Connections{}


        Selector {
        id: cameraSelector
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 20
        
        // 绑定数据
        currentCameraId: selectedCameraId  // 双向绑定当前选中
        cameraList: cameraListFromBackend   // 绑定摄像机列表
        
        // 监听选择变化
        onCameraChanged: function(newCameraId) {
            // 1. 更新本地状态
            selectedCameraId = newCameraId
            
            // 2. 调用C++后端切换摄像机
            if (typeof backend !== "undefined") {
                backend.switchCamera(newCameraId)  // C++ Q_INVOKABLE 函数
            }
            
            // 3. 可选：显示切换提示
            toast.show(`已切换到 ${newCameraId}`, "info")
        }
    }

       ColumnLayout{
        anchors.centerIn:parent
        spacing: 20
        Text {text:"视频推理";color: "white"; font.pixelSize: 24;font.bold: true;Layout.alignment: Qt.AlignHCenter}
       Rectangle {
                    width: 640; height: 480; color: "black"; border.color: "lime"
                    Image { id: liveView; anchors.fill: parent; fillMode: Image.PreserveAspectFit; cache: false }

                      Connections {
                target: backend
                function oncameraReady() { liveView.source = "image://live/frame_" + Math.random() }
            }
                }
     
      RowLayout {
        Layout.alignment: Qt.AlignHCenter  // 整行居中对齐
        spacing: 20  // 两个按钮之间的间距
        
        Button { 
            text: "开始推理"
            onClicked: backend.startnormalCamera()
        }
        Button { 
            text: "停止推理"
            onClicked: backend.stopCamera()
        }
       Button {
    id: uploadBtn
    text: "人脸比对"
    enabled: true // 初始启用

    onClicked: {
        enabled = false; // 点击后立刻禁用
        userInfoDialog.open();; 
        
        busyTimer.start(); 
    }
}

Timer {
    id: busyTimer
    interval: 3000 // 假设上传耗时3秒，或者根据实际逻辑调整
    onTriggered: uploadBtn.enabled = true
}
    }
    Text {
    text: "当前识别: " + backend.userName + " (ID: " + backend.userId + ")"
    color: "white"
    font.pixelSize: 24
    font.bold: true
    
    // 关键代码：固定到右上角
    anchors.top: parent.down
    anchors.right: parent.right
    
    // 添加一点边距，这样不会贴着屏幕边缘太死板
    anchors.topMargin: 20
    anchors.rightMargin: 20
}
       }
       }
    }
}