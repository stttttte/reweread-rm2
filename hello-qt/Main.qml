import QtQuick

// 触摸验证:点哪里画个圈 + 计数。用来确认坐标/Y轴是否正确。
Item {
    id: root
    width: 1404
    height: 1872
    property int taps: 0
    property real tx: 702
    property real ty: 936

    Rectangle { anchors.fill: parent; color: "white" }

    Rectangle {
        anchors.centerIn: parent
        width: 1100; height: 520
        color: "white"; border.color: "black"; border.width: 8; radius: 24
        Column {
            anchors.centerIn: parent; spacing: 30
            Text { anchors.horizontalCenter: parent.horizontalCenter
                text: "墨阅 · REweread"; font.pixelSize: 88; font.bold: true; color: "black" }
            Text { anchors.horizontalCenter: parent.horizontalCenter
                text: "触摸测试 · 点屏幕任意处"; font.pixelSize: 48; color: "black" }
            Text { anchors.horizontalCenter: parent.horizontalCenter
                text: "已点 " + root.taps + " 次  最后=(" + Math.round(root.tx) + "," + Math.round(root.ty) + ")"
                font.pixelSize: 40; color: "#333333" }
        }
    }

    // 点击标记(空心圈)
    Rectangle {
        x: root.tx - 60; y: root.ty - 60
        width: 120; height: 120; radius: 60
        color: "transparent"; border.color: "black"; border.width: 6
    }

    // 四角标记
    Repeater {
        model: [[0,0],[1,0],[0,1],[1,1]]
        Rectangle {
            width: 100; height: 100; color: "black"
            x: modelData[0] === 0 ? 0 : root.width - width
            y: modelData[1] === 0 ? 0 : root.height - height
        }
    }

    MouseArea {
        anchors.fill: parent
        onPressed: (m) => { root.tx = m.x; root.ty = m.y; root.taps += 1 }
        onPositionChanged: (m) => { root.tx = m.x; root.ty = m.y }
    }
}
