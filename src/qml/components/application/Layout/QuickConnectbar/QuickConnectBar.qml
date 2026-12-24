import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Material

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Core

Rectangle {
    id: root
    height: 48
    color: Theme.colorBackground.light

    border {
        color: Theme.colorSurface.border
        width: 1
    }

    Layout.fillWidth: true

    RowLayout {
        spacing: 12

        anchors {
            fill: parent
            leftMargin: 15
            rightMargin: 15
        }

        Text {
            text: "QUICK CONNECT:"
            font.bold: true
            font.pixelSize: 11
            color: Theme.colorSurface.contrast
            opacity: 0.7
        }

        ProtocolButton {
            icon: "ssh"
            label: "SSH"
            onClicked: connectionDialog.open()
        }

        ProtocolButton {
            icon: "serial"
            label: "Serial"
        }

        ProtocolButton {
            icon: "sftp"
            label: "SFTP"
        }

        ProtocolButton {
            icon: "telnet"
            label: "Telnet"
        }

        Item {
            Layout.fillWidth: true
        }

        // Optional: Global Search or Status indicators could go here
    }

    component ProtocolButton: Item {
        id: btn
        implicitWidth: layout.implicitWidth + 24
        implicitHeight: 32

        property string icon: ""
        property string label: ""

        signal clicked

        Rectangle {
            anchors.fill: parent
            radius: 16
            color: mouseArea.containsMouse ? Theme.colorSurface.light : "transparent"

            border {
                color: Theme.colorSurface.border
                width: 1
            }

            Behavior on color {
                ColorAnimation {
                    duration: 150
                }
            }

            RowLayout {
                id: layout
                anchors.centerIn: parent
                spacing: 8

                CoreIcon {
                    source: "qrc:/Cosmonix/Assets/icons/protocol/" + btn.icon + ".svg"
                    width: 16
                    height: 16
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
            cursorShape: Qt.PointingHandCursor
            onClicked: btn.clicked()
        }
    }
}
