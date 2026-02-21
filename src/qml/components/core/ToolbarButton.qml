import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

import Cosmonix.Components

Rectangle {
        id: root
        radius: 6 // Matching rounded aesthetic
        color: toolbarBtnMouseArea.containsMouse ? Theme.colorSurface.light : "transparent"

        property string iconSource: ""
        property string tooltipText: ""

        signal clicked

        Layout.preferredWidth: 32
        Layout.preferredHeight: 32

        Behavior on color {
            ColorAnimation { duration: 150 }
        }

        CoreIcon {
            source: root.iconSource
            width: 18
            height: 18
            color: Theme.colorSurface.contrast
            opacity: root.enabled ? (toolbarBtnMouseArea.containsMouse ? 1.0 : 0.7) : 0.3

            anchors {
                centerIn: parent
            }
        }

        MouseArea {
            id: toolbarBtnMouseArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.clicked()

            ToolTip.visible: toolbarBtnMouseArea.containsMouse && root.tooltipText !== ""
            ToolTip.text: root.tooltipText
            ToolTip.delay: 500
        }
    }
