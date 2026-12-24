import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Material

import Cosmonix.Components

Item {
    id: root

    property string icon: ""
    property string label: ""
    property bool active: false

    signal clicked

    Layout.alignment: Qt.AlignHCenter
    Layout.preferredWidth: 48
    Layout.preferredHeight: 48

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: root.active ? Theme.colorPrimary.light : (mouseArea.containsMouse ? Theme.colorSurface.light : "transparent")

        Behavior on color {
            ColorAnimation { duration: 150 }
        }

        CoreIcon {
            width: 24
            height: 24
            source: "qrc:/Cosmonix/Assets/icons/navigation/" + root.icon + ".svg"
            color: root.active ? Theme.colorPrimary.contrast : (mouseArea.containsMouse ? Theme.colorSurface.contrast : Theme.colorBackground.contrast)
            opacity: root.active || mouseArea.containsMouse ? 1.0 : 0.8

            anchors {
                centerIn: parent
            }
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()

        ToolTip.visible: containsMouse
        ToolTip.text: root.label
        ToolTip.delay: 500
    }
}

