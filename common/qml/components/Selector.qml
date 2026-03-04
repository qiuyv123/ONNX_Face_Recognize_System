// CameraSelector.qml
import QtQuick 
import QtQuick.Controls 
import QtQuick.Layouts  

// ★ 组件根元素：Item（无形容器，便于嵌入任何布局）
Item {
    // === 外部可配置的属性（API）===
    
    // 当前选中的摄像机ID（双向绑定）
    property string currentCameraId: ""
    
    // 摄像机列表数据（从C++传入）
    // 格式：[ {id: "CAM-001", name: "大门", location: "东门", active: true} , ... ]
    property var cameraList: []
    
    // 组件尺寸
    width: 200
    height: 40
    
    // 当选择变化时，通知外部（用于调用C++切换接口）
    signal cameraChanged(string newCameraId)
    
    // === 内部状态（私有）===
    
    // 下拉列表是否展开
    property bool __expanded: false
    
    // 点击外部区域时收起（关键！）
    MouseArea {
        anchors.fill: parent
        z: -1  // 放在底层，不阻挡正常点击
        enabled: __expanded  // 只在展开时生效
        onClicked: __expanded = false  // 点击外部 → 收起
    }
    
    // === 主显示区域（按钮样式）===
    
    Rectangle {
        id: selectorButton
        anchors.fill: parent
        color: __expanded ? "#444" : "#333"  // 展开时高亮背景
        border.color: "#555"
        border.width: 1
        radius: 6
        // 点击切换展开状态
        MouseArea {
            anchors.fill: parent
            onClicked: __expanded = !__expanded
        }
        
        // 左侧：显示当前摄像机信息
        RowLayout {
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8
            
            // 在线状态指示器
            Rectangle {
                width: 8; height: 8; radius: 4
                color: __currentCameraActive ? "#4CAF50" : "#999"  // 绿=在线，灰=离线
                visible: __currentCameraId !== ""
            }
            
            // 摄像机ID + 名称
            Text {
                text: __currentCameraId === "" ? "请选择摄像机" : 
                      `${__currentCameraId} · ${__currentCameraName}`
                color: "white"
                font.pixelSize: 14
                elide: Text.ElideRight  // 文字过长显示...
                width: parent.width - 30
            }
        }
        
        // 右侧：下拉箭头（带旋转动画）
        Text {
            id: arrowIcon
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: "▼"
            color: "#AAA"
            font.pixelSize: 12
            // ★ 动画：展开时箭头旋转180°
            rotation: __expanded ? 180 : 0
            Behavior on rotation { 
                NumberAnimation { duration: 150; easing.type: Easing.OutQuad } 
            }
        }
    }
    
    // === 下拉列表（Popup样式）===
    
    Rectangle {
        id: dropdownList
        // 位置：紧贴按钮下方
        x: 0
        y: selectorButton.height + 4
        width: selectorButton.width
        // ★ 高度动画：展开时根据内容计算，收起时高度为0
        height: __expanded ? contentColumn.height + 10 : 0
        color: "#2A2A2A"
        border.color: "#555"
        border.width: 1
        radius: 6
        visible: __expanded  // 高度为0时隐藏，避免接收点击
        
        // 列表内容容器
        Column {
            id: contentColumn
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 5
            spacing: 2
            
            // ★ 动态生成列表项（Repeater）
            Repeater {
                model: cameraList  // 绑定外部传入的列表
               // 单个选项的模板
               
                Rectangle {
                    width: parent.width
                    height: 36
                    color: {
                        if (modelData.id === currentCameraId) return "#3A7BD5"  // 选中项蓝色
                        if (mouseArea.containsMouse) return "#444"  // 悬停高亮
                        return "transparent"
                    }
                    radius: 4
                    // 点击选项
                    MouseArea {
                        id: mouseArea
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            // 1. 更新选中状态
                            currentCameraId = modelData.id
                            // 2. 收起下拉列表
                            __expanded = false
                            // 3. 通知外部（调用C++切换接口）
                            cameraChanged(modelData.id)
                        }
                    }
                    
                    // 选项文字：ID + 名称 + 位置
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
                    
                    // 在线状态指示器（右侧）
                    Rectangle {
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        width: 6; height: 6; radius: 3
                        color: modelData.active ? "#4CAF50" : "#666"
                    }
                }
            }
            
            // 空状态提示
            Text {
                text: cameraList.length === 0 ? "暂无可用摄像机" : ""
                color: "#666"
                font.pixelSize: 12
                anchors.horizontalCenter: parent.horizontalCenter
                visible: cameraList.length === 0
            }
        }
        
        // ★ 展开/收起动画
        Behavior on height {
            NumberAnimation { 
                duration: 200
                easing.type: Easing.OutQuad
            }
        }
    }
    
    // === 内部辅助属性（计算当前选中摄像机的详细信息）===
    
    property string __currentCameraName: {
        // 在cameraList中查找当前ID对应的name
        var cam = cameraList.find(function(c) { return c.id === currentCameraId })
        return cam ? cam.name : ""
    }
    
    property bool __currentCameraActive: {
        var cam = cameraList.find(function(c) { return c.id === currentCameraId })
        return cam ? cam.active : false
    }
}