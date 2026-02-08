import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Material

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Core

Rectangle {
    id: root

    Connections {
        target: SessionManager
        function onSessionCreated(session) {
            // Auto-show SFTP panel on first SSH session creation
            if (session.protocol === "ssh" || session.sftpClient !== undefined) {
                NavigationManager.activePanelIndex = NavigationManager.panelSFTP;
            }
        }
    }
    width: NavigationManager.sidePanelVisible ? 300 : 0
    visible: width > 0
    clip: true
    Layout.fillHeight: true
    color: Theme.colorSurface.light
    border.color: Theme.colorSurface.border
    border.width: 1

    Behavior on width {
        NumberAnimation {
            duration: 200
            easing.type: Easing.InOutQuad
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 15
        spacing: 15
        visible: root.width > 200 // Prevent text squishing during animation

        Text {
            id: panelTitle
            text: {
                switch (NavigationManager.activePanelIndex) {
                case NavigationManager.panelSessions:
                    return "SESSIONS";
                case NavigationManager.panelBookmarks:
                    return "BOOKMARKS";
                case NavigationManager.panelSFTP:
                    return "SFTP";
                case NavigationManager.panelSFTP:
                    return "SFTP";
                default:
                    return "";
                }
            }
            color: Theme.colorBackground.contrast
            font.bold: true
            font.pixelSize: 14
        }

        StackLayout {
            id: stack
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: NavigationManager.activePanelIndex

            // Index 0: Sessions
            ColumnLayout {
                spacing: 10
                ListView {
                    id: sessionListView
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: SessionManager.sessions
                    spacing: 4
                    clip: true
                    delegate: ItemDelegate {
                        id: sessionDelegate
                        width: sessionListView.width
                        height: 44

                        required property string name
                        required property string id

                        contentItem: RowLayout {
                            spacing: 12
                            Rectangle {
                                Layout.preferredWidth: 8
                                Layout.preferredHeight: 8
                                radius: 4
                                color: SessionManager.activeSession && SessionManager.activeSession.sessionId === id ? Theme.colorPrimary.light : "transparent"
                                border.color: Theme.colorSurface.border
                                border.width: 1
                            }
                            Text {
                                text: name
                                color: SessionManager.activeSession && SessionManager.activeSession.sessionId === id ? Theme.colorPrimary.light : Theme.colorSurface.contrast
                                verticalAlignment: Text.AlignVCenter
                                font.family: Theme.primaryFont
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                            }
                        }

                        background: Rectangle {
                            color: sessionDelegate.hovered ? Theme.colorSurface.border : "transparent"
                            radius: 6
                        }

                        onClicked: SessionManager.setSessionActiveById(id)
                    }
                }

                CButton {
                    text: "New Session"
                    Layout.fillWidth: true
                    onClicked: connectionDialog.open()
                }
            }

            // Index 1: Bookmarks
            CenterPlaceholder {
                text: "No Bookmarks yet"
            }

            // Index 2: SFTP
            SftpTreeView {
                Layout.fillWidth: true
                Layout.fillHeight: true
            }
        }
    }

    component CenterPlaceholder: Item {
        property string text: ""
        Text {
            anchors.centerIn: parent
            text: parent.text
            color: Theme.colorSurface.contrast
            opacity: 0.5
            font.pixelSize: 12
        }
    }
}
