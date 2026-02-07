import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Core

ColumnLayout {
    id: root
    spacing: 0

    property int currentTabIndex: 0

    // Tab Bar for active sessions
    Rectangle {
        Layout.fillWidth: true
        height: 40
        color: Theme.colorBackground.dark

        RowLayout {
            anchors.fill: parent
            spacing: 0

            TabBar {
                id: tabBar
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: root.currentTabIndex

                background: Rectangle {
                    color: "transparent"
                }

                TabButton {
                    text: "Home"
                    width: 120
                    height: 40
                    contentItem: Text {
                        text: parent.text
                        color: parent.checked ? Theme.colorPrimary.light : Theme.colorSurface.contrast
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.bold: parent.checked
                    }
                    background: Rectangle {
                        color: parent.checked ? Theme.colorSurface.light : "transparent"
                        Rectangle {
                            anchors.bottom: parent.bottom
                            width: parent.width
                            height: 2
                            color: Theme.colorPrimary.light
                            visible: parent.parent.checked
                        }
                    }
                    onClicked: {
                        root.currentTabIndex = 0
                        SessionManager.activeSession = null
                    }
                }

                Repeater {
                    model: SessionManager.sessions
                    TabButton {
                        text: modelData.name
                        width: 160
                        height: 40

                        required property var modelData

                        contentItem: RowLayout {
                            spacing: 8
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 4

                            Text {
                                text: parent.parent.text
                                Layout.fillWidth: true
                                color: parent.parent.checked ? Theme.colorPrimary.light : Theme.colorSurface.contrast
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideRight
                                font.bold: parent.parent.checked
                            }

                            ToolButton {
                                text: "\uf00d" // times
                                font.family: "Font Awesome 6 Free"
                                Layout.preferredWidth: 24
                                Layout.preferredHeight: 24
                                onClicked: SessionManager.closeSession(modelData.id)
                                contentItem: Text {
                                    text: parent.text
                                    font.family: parent.font.family
                                    font.pixelSize: 12
                                    color: Theme.colorSurface.contrast
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    color: parent.hovered ? Theme.colorSurface.border : "transparent"
                                    radius: 12
                                }
                            }
                        }

                        background: Rectangle {
                            color: parent.checked ? Theme.colorSurface.light : "transparent"
                            Rectangle {
                                anchors.bottom: parent.bottom
                                width: parent.width
                                height: 2
                                color: Theme.colorPrimary.light
                                visible: parent.parent.checked
                            }
                        }

                        onClicked: SessionManager.activeSession = modelData
                    }
                }
            }

            // Add Button
            ToolButton {
                text: "\uf067" // plus
                font.family: "Font Awesome 6 Free"
                Layout.preferredWidth: 40
                Layout.preferredHeight: 40
                onClicked: connectionDialog.open()
                contentItem: Text {
                    text: parent.text
                    font.family: parent.font.family
                    font.pixelSize: 16
                    color: Theme.colorSurface.contrast
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }

    // Content Stack
    StackLayout {
        id: stackLayout
        Layout.fillWidth: true
        Layout.fillHeight: true
        currentIndex: root.currentTabIndex

        // Home Screen (Welcome)
        ScreenHome {}

        // Active Sessions
        Repeater {
            model: SessionManager.sessions
            ScreenTerminal {
                required property var modelData
                session: modelData
            }
        }
    }

    Connections {
        target: SessionManager
        function onActiveSessionChanged() {
            if (!SessionManager.activeSession) {
                root.currentTabIndex = 0;
                return;
            }

            // Find index of the active session
            let sessions = SessionManager.sessions;
            for (let i = 0; i < sessions.length; i++) {
                if (sessions[i].id === SessionManager.activeSession.id) {
                    root.currentTabIndex = i + 1; // +1 because 0 is Home
                    break;
                }
            }
        }
    }
}
