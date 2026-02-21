import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Material

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Core

Rectangle {
    id: root
    width: NavigationManager.sidePanelVisible ? 300 : 0
    color: Theme.colorSurface.light
    visible: width > 0
    clip: true

    border {
        color: Theme.colorSurface.border
        width: 1
    }

    Layout.fillHeight: true

    Behavior on width {
        NumberAnimation {
            duration: 200
            easing.type: Easing.InOutQuad
        }
    }

    ColumnLayout {
        spacing: 15
        visible: root.width > 200 // Prevent text squishing during animation

        anchors {
            fill: parent
            margins: 15
        }

        Text {
            id: panelTitle
            color: Theme.colorBackground.contrast
            font.bold: true
            font.pixelSize: 14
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
        }

        StackLayout {
            id: stack
            currentIndex: NavigationManager.activePanelIndex

            Layout.fillWidth: true
            Layout.fillHeight: true

            // Index 0: Sessions
            ColumnLayout {
                spacing: 10

                ListView {
                    id: sessionListView
                    spacing: 4
                    clip: true

                    model: SessionManager.sessions

                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    delegate: ItemDelegate {
                        id: sessionDelegate
                        width: sessionListView.width
                        height: 44

                        required property string name
                        required property string id

                        background: Rectangle {
                            color: sessionDelegate.hovered ? Theme.colorSurface.border : "transparent"
                            radius: 6
                        }

                        contentItem: RowLayout {
                            spacing: 12

                            Rectangle {
                                radius: 4
                                color: SessionManager.activeSession && SessionManager.activeSession.sessionId === id ? Theme.colorPrimary.light : "transparent"

                                border {
                                    color: Theme.colorSurface.border
                                    width: 1
                                }

                                Layout.preferredWidth: 8
                                Layout.preferredHeight: 8
                            }

                            Text {
                                text: name
                                color: SessionManager.activeSession && SessionManager.activeSession.sessionId === id ? Theme.colorPrimary.light : Theme.colorSurface.contrast
                                font.family: Theme.primaryFont
                                elide: Text.ElideRight
                                verticalAlignment: Text.AlignVCenter

                                Layout.fillWidth: true
                            }
                        }

                        onClicked: SessionManager.setSessionActiveById(id)
                    }
                }

                CoreButton {
                    text: "New Session"
                    Layout.fillWidth: true
                    onClicked: connectionDialog.open()
                }
            }

            Item {
                Text {
                    anchors.centerIn: parent
                    text: "No Bookmarks yet"
                    color: Theme.colorSurface.contrast
                    opacity: 0.5
                    font.pixelSize: 12
                }
            }

            // Index 2: SFTP
            SftpTreeView {
                Layout.fillWidth: true
                Layout.fillHeight: true
            }
        }
    }

    ///////////////////////
    //--- Connections ---//
    ///////////////////////

    Connections {
        target: SessionManager

        function onSessionCreated(session) {
            // Auto-show SFTP panel on first SSH session creation
            if (session.protocol === "ssh" || session.sftpClient !== undefined) {
                NavigationManager.activePanelIndex = NavigationManager.panelSFTP;
            }
        }
    }
}
