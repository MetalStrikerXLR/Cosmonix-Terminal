import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Material

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Core

Rectangle {
    id: root
    height: 48
    Layout.fillWidth: true
    color: Theme.colorBackground.light
    border.color: Theme.colorSurface.border
    border.width: 1

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 15
        anchors.rightMargin: 15
        spacing: 12

        Text {
            text: "QUICK CONNECT:"
            font.bold: true
            font.pixelSize: 11
            color: Theme.colorSurface.contrast
            opacity: 0.7
        }

        ProtocolButton {
            icon: "\uf0c1" // link
            label: "SSH"
            onClicked: connectionDialog.open()
        }

        ProtocolButton {
            icon: "\uf2db" // microchip
            label: "Serial"
        }

        ProtocolButton {
            icon: "\uf15b" // file
            label: "SFTP"
        }

        ProtocolButton {
            icon: "\uf390" // network-wired
            label: "Telnet"
        }

        Item {
            Layout.fillWidth: true
        }

        // Optional: Global Search or Status indicators could go here
    }

    component ProtocolButton: Item {
        id: btn
        property string icon: ""
        property string label: ""
        signal clicked

        implicitWidth: layout.implicitWidth + 24
        implicitHeight: 32

        Rectangle {
            anchors.fill: parent
            radius: 16
            color: mouseArea.hovered ? Theme.colorSurface.border : "transparent"
            border.color: Theme.colorSurface.border
            border.width: 1

            RowLayout {
                id: layout
                anchors.centerIn: parent
                spacing: 8
                Text {
                    text: btn.icon
                    font.family: "Font Awesome 6 Free"
                    font.pixelSize: 14
                    color: Theme.colorPrimary.light
                }
                Text {
                    text: btn.label
                    font.pixelSize: 12
                    color: Theme.colorSurface.contrast
                }
            }
        }

        MouseArea {
            id: mouseArea
            anchors.fill: parent
            hoverEnabled: true
            onClicked: btn.clicked()
        }
    }
}
