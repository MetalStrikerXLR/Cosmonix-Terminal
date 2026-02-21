import QtQuick
import QtQuick.Layouts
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
        height: 40
        color: Theme.colorSurface.light // "Chrome" background

        Layout.fillWidth: true

        Row {
            anchors.fill: parent
            spacing: 0

            TabBar {
                id: tabBar
                height: parent.height
                position: TabBar.Footer
                currentIndex: root.currentTabIndex

                background: Rectangle {
                    color: "transparent"
                }

                TabButton {
                    text: "Home"
                    width: 120
                    height: parent.height
                    
                    anchors {
                        verticalCenter: parent.verticalCenter
                    }

                    contentItem: Text {
                        text: parent.text
                        color: parent.checked ? Theme.colorPrimary.light : Theme.colorSurface.contrast
                        font.bold: parent.checked
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }

                    background: Rectangle {
                        color: parent.checked ? Theme.colorBackground.dark : "transparent"

                        Rectangle{width: 1; height: parent.height; color: Theme.colorSurface.border; anchors.left: parent.left}
                        Rectangle{width: 1; height: parent.height; color: Theme.colorSurface.border; anchors.right: parent.right}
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
                        height: parent.height

                        required property var modelData

                        anchors {
                            verticalCenter: parent.verticalCenter
                        }

                        contentItem: RowLayout {
                            spacing: 8

                            anchors {
                                fill: parent
                                leftMargin: 12
                                rightMargin: 4
                            }

                            Text {
                                text: parent.parent.text
                                color: parent.parent.checked ? Theme.colorPrimary.light : Theme.colorSurface.contrast
                                font.bold: parent.parent.checked
                                elide: Text.ElideRight
                                verticalAlignment: Text.AlignVCenter

                                Layout.fillWidth: true
                            }

                            ToolButton {
                                text: "\uf00d" // times
                                font.family: "Font Awesome 6 Free"

                                Layout.preferredWidth: 24
                                Layout.preferredHeight: 24

                                contentItem: Item {
                                    CoreIcon {
                                        width: 12
                                        height: 12
                                        source: "qrc:/Cosmonix/Assets/icons/actions/close.svg"
                                        color: Theme.colorSurface.contrast

                                        anchors {
                                            centerIn: parent
                                        }
                                    }
                                }

                                background: Rectangle {
                                    color: parent.hovered ? Theme.colorSurface.border : "transparent"
                                    radius: 12
                                }

                                onClicked: SessionManager.closeSession(modelData.id)
                            }
                        }

                        background: Rectangle {
                            color: parent.checked ? Theme.colorBackground.dark : "transparent"

                            Rectangle{width: 1; height: parent.height; color: Theme.colorSurface.border; anchors.left: parent.left}
                            Rectangle{width: 1; height: parent.height; color: Theme.colorSurface.border; anchors.right: parent.right}
                        }

                        onClicked: SessionManager.activeSession = modelData
                    }
                }

            }

            // Add Button
            ToolButton {
                width: 40
                height: 40
                text: "+" // plus
                font.family: "Font Awesome 6 Free"

                contentItem: Item {
                    CoreIcon {
                        anchors.centerIn: parent
                        source: "qrc:/Cosmonix/Assets/icons/actions/add.svg"
                        width: 16
                        height: 16
                        color: Theme.colorSurface.contrast
                    }
                }

                onClicked: connectionDialog.open()
            }
        }
    }

    /////////////////////////
    //--- Content Stack ---//
    /////////////////////////

    StackLayout {
        id: stackLayout
        currentIndex: root.currentTabIndex

        Layout.fillWidth: true
        Layout.fillHeight: true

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

    ///////////////////////
    //--- Connections ---//
    ///////////////////////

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
