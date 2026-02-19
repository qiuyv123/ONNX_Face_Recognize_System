import QtQuick
import QtQuick.Controls

// 根节点（这里是一个带绿色边框的黑框）
Rectangle {
    id: root
    width: 640
    height: 480
    color: "black"
    border.color: "lime"
    border.width: 2

    // ==========================================
    // 接口定义区 (对外的开放的 API)
    // ==========================================
    
    // 1. 暴露内部 Image 的 source 属性给外部，让外部可以修改图片地址
    property alias imageSource: liveView.source 
    
    // 2. 暴露一个自定义的标题文本给外部
    property string titleText: "监控画面"
    
    // 3. 定义一个信号，当别人点击这个画面时通知外部
    signal clicked() 

    // ==========================================
    // 内部实现区 (外面看不见这里的 id)
    // ==========================================
    
    // 标题文字
    Text {
        text: root.titleText // 使用上面定义的对外属性
        color: "lime"
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
    }

    // 真正显示图片的控件
    Image {
        id: liveView
        anchors.fill: parent
        anchors.margins: 25 // 留出一点边距，别挡住标题
        fillMode: Image.PreserveAspectFit
        cache: false
        // source 属性已经被上面的 alias 暴露出去了
    }

    // 鼠标点击事件
    MouseArea {
        anchors.fill: parent
        onClicked: root.clicked() // 触发向外发送的信号
    }
}