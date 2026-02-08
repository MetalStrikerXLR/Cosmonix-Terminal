import QtQuick
import QtQuick.Effects

Item {
    id: root

    // Public API matching IconImage
    property alias source: icon.source
    property color color: "transparent"

    Image {
        id: icon
        anchors.fill: parent
        sourceSize.width: width
        sourceSize.height: height
        fillMode: Image.PreserveAspectFit
        smooth: true
        mipmap: true
        visible: false
    }

    MultiEffect {
        source: icon
        anchors.fill: icon
        colorization: 1.0
        brightness: 1.0
        colorizationColor: root.color
    }
}
