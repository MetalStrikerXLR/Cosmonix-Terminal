import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Core

Rectangle {
    id: root
    color: Theme.colorBackground.dark

    Flickable {
        anchors.fill: parent
        contentWidth: parent.width
        contentHeight: contentColumn.implicitHeight + 100
        clip: true

        ColumnLayout {
            id: contentColumn
            width: Math.min(parent.width - 80, 1000)
            spacing: 40

            anchors {
                horizontalCenter: parent.horizontalCenter
                top: parent.top
                topMargin: 60
            }

            // Header Section
            ColumnLayout {
                spacing: 12

                Text {
                    text: "Welcome to Cosmonix"
                    font.pixelSize: 32
                    font.bold: true
                    color: Theme.colorBackground.contrast
                }

                Text {
                    text: "Automated session management and multi-protocol terminal emulation."
                    font.pixelSize: 16
                    color: Theme.colorSurface.contrast
                }
            }

            // Quick Actions
            RowLayout {
                spacing: 20

                Layout.fillWidth: true

                ActionCard {
                    title: "New Session"
                    description: "Connect via SSH, Serial, or Telnet"
                    icon: "\uf120"
                    accentColor: Theme.colorPrimary.light

                    onClicked: connectionDialog.open()
                }

                ActionCard {
                    title: "SFTP Browser"
                    description: "Manage remote files securely"
                    icon: "\uf07b"
                    accentColor: "#00B8D9"

                    onClicked: NavigationManager.showPanel(NavigationManager.panelSFTP)
                }

                ActionCard {
                    title: "Settings"
                    description: "Configure themes and behavior"
                    icon: "\uf013"
                    accentColor: "#36B37E"

                    onClicked: NavigationManager.showPanel(NavigationManager.panelSettings)
                }
            }

            // Recent Sessions Section
            ColumnLayout {
                spacing: 20

                Layout.fillWidth: true

                Text {
                    text: "RECENT SESSIONS"
                    font.pixelSize: 12
                    font.bold: true
                    color: Theme.colorSurface.contrast
                    opacity: 0.6
                }

                Flow {
                    spacing: 16

                    Layout.fillWidth: true

                    Repeater {
                        model: 4 // Just placeholder for now

                        Rectangle {
                            width: 220
                            height: 80
                            color: Theme.colorSurface.light
                            radius: 12

                            border {
                                color: Theme.colorSurface.border
                                width: 1
                            }

                            RowLayout {
                                spacing: 12

                                anchors {
                                    fill: parent
                                    margins: 15
                                }

                                Rectangle {
                                    width: 40
                                    height: 40
                                    radius: 20
                                    color: Theme.colorSurface.border

                                    Text {
                                        text: "\uf2db"
                                        font.family: "Font Awesome 6 Free"
                                        color: Theme.colorPrimary.light

                                        anchors {
                                            centerIn: parent
                                        }
                                    }
                                }

                                ColumnLayout {
                                    spacing: 2

                                    Text {
                                        text: "Production Server"
                                        color: Theme.colorBackground.contrast
                                        font.bold: true
                                        font.pixelSize: 14
                                    }

                                    Text {
                                        text: "Last connected 2h ago"
                                        color: Theme.colorSurface.contrast
                                        font.pixelSize: 11
                                    }
                                }
                            }

                            MouseArea {
                                anchors.fill: parent
                                hoverEnabled: true

                                onEntered: parent.border.color = Theme.colorPrimary.light
                                onExited: parent.border.color = Theme.colorSurface.border
                                onClicked: {}
                            }
                        }
                    }
                }
            }
        }
    }

    // Custom Component for Action Cards
    component ActionCard: Rectangle {
        id: card
        radius: 16
        color: Theme.colorSurface.light

        property string title: ""
        property string description: ""
        property string icon: ""
        property color accentColor: Theme.colorPrimary.light

        signal clicked

        border {
            color: mouseArea.containsMouse ? card.accentColor : Theme.colorSurface.border
            width: 1
        }

        Layout.fillWidth: true
        Layout.preferredHeight: 160

        ColumnLayout {
            spacing: 15

            anchors {
                fill: parent
                margins: 25
            }

            Text {
                text: card.icon
                font.family: "Font Awesome 6 Free"
                font.pixelSize: 32
                color: card.accentColor
            }

            ColumnLayout {
                spacing: 4

                Text {
                    text: card.title
                    color: Theme.colorBackground.contrast
                    font.bold: true
                    font.pixelSize: 18
                }

                Text {
                    text: card.description
                    color: Theme.colorSurface.contrast
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap

                    Layout.fillWidth: true
                }
            }
        }

        MouseArea {
            id: mouseArea
            anchors.fill: parent
            hoverEnabled: true

            onClicked: card.clicked()
        }
    }
}
