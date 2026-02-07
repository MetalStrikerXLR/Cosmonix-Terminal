pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Controls.Material

import Cosmonix.Components
import Cosmonix.Modules.Core

Rectangle {
    id: root
    color: Theme.colorBackground.light

    ///////////////////////////
    //--- Global Dialogs ---//
    ///////////////////////////
    ConnectionDialog {
        id: connectionDialog
    }

    Shortcut {
        sequence: "Ctrl+F"
        onActivated: {
            if (SessionManager.activeSession) {
                terminal.searchVisible = !terminal.searchVisible;
            }
        }
    }

    Shortcut {
        sequence: "Escape"
        enabled: terminal.searchVisible
        onActivated: terminal.searchVisible = false
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        ///////////////////////
        //--- Side Rail ---//
        ///////////////////////
        Rectangle {
            id: sideRail
            Layout.fillHeight: true
            Layout.preferredWidth: Resp.width(64)
            color: Theme.colorBackground.dark
            border.color: Theme.colorSurface.border
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.topMargin: Resp.height(20)
                spacing: Resp.height(20)

                // Placeholder for Icons
                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: Resp.width(40)
                    Layout.preferredHeight: Layout.preferredWidth
                    radius: 4
                    color: Theme.colorPrimary.light
                }

                Item {
                    Layout.fillHeight: true
                }
            }
        }

        /////////////////////////////
        //--- Session Side Panel ---//
        /////////////////////////////
        Rectangle {
            id: sidePanel
            Layout.fillHeight: true
            Layout.preferredWidth: Resp.width(300)
            color: Theme.colorSurface.light
            border.color: Theme.colorSurface.border
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Resp.avg(15)

                Text {
                    text: "SESSIONS"
                    color: Theme.colorBackground.contrast
                    font.bold: true
                    font.pixelSize: Resp.avg(14)
                }

                ListView {
                    id: sessionListView
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: SessionManager.sessions
                    spacing: 4
                    delegate: ItemDelegate {
                        id: sessionDelegate
                        width: sessionListView.width
                        height: Resp.height(44)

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
                            }
                        }

                        background: Rectangle {
                            color: sessionDelegate.hovered ? Theme.colorSurface.border : "transparent"
                            radius: 6
                            Behavior on color {
                                ColorAnimation {
                                    duration: 100
                                }
                            }
                        }

                        onClicked: SessionManager.setSessionActiveById(id)
                    }
                }

                CButton {
                    text: "+ New SSH Session"
                    Layout.fillWidth: true
                    onClicked: connectionDialog.open()
                }
            }
        }

        //////////////////////////
        //--- Main Workspace ---//
        //////////////////////////
        Rectangle {
            id: mainWorkspace
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "black"

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // Tab Bar
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Resp.height(40)
                    color: Theme.colorBackground.dark

                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: Resp.width(10)
                        spacing: Resp.width(2)

                        Repeater {
                            model: SessionManager.sessions
                            delegate: Rectangle {
                                required property var modelData
                                required property int index

                                width: Resp.width(160)
                                height: 40
                                color: (SessionManager.activeSession && SessionManager.activeSession.sessionId === modelData.id) ? "black" : Theme.colorBackground.dark
                                border.color: Theme.colorSurface.border
                                radius: 4

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 12
                                    anchors.rightMargin: 8
                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.name
                                        color: (SessionManager.activeSession && SessionManager.activeSession.sessionId === modelData.id) ? Theme.colorPrimary.light : Theme.colorSurface.contrast
                                        elide: Text.ElideRight
                                        font.pixelSize: 12
                                    }

                                    // Close button
                                    Text {
                                        text: "×"
                                        color: closeMouse.containsMouse ? Theme.colorError.light : Theme.colorSurface.contrast
                                        font.pixelSize: 18
                                        MouseArea {
                                            id: closeMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            onClicked: SessionManager.closeSession(modelData.id)
                                        }
                                    }
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: SessionManager.setSessionActiveById(modelData.id)
                                }
                            }
                        }
                    }
                }

                // Terminal View Container
                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 0

                    TerminalRenderer {
                        id: terminal
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        buffer: SessionManager.activeSession ? SessionManager.activeSession.buffer : null
                        active: true

                        onBufferChanged: {
                            if (buffer) {
                                forceActiveFocus();
                            }
                        }

                        onSendData: data => {
                            if (SessionManager.activeSession) {
                                SessionManager.activeSession.writeData(data);
                            }
                        }

                        onContextMenuRequested: (x, y) => {
                            terminalContextMenu.popup(terminal, x, y);
                        }

                        onSearchVisibleChanged: {
                            if (searchVisible && terminal.hasSelection) {
                                searchField.text = terminal.selectedText;
                            }
                        }

                        // Focus border
                        Rectangle {
                            anchors.fill: parent
                            color: "transparent"
                            border.color: terminal.activeFocus ? Theme.colorPrimary.light : "transparent"
                            border.width: 1
                            opacity: 0.3
                        }

                        // Search Bar UI
                        Rectangle {
                            id: searchBar
                            visible: terminal.searchVisible
                            anchors.top: parent.top
                            anchors.right: parent.right
                            anchors.rightMargin: scrollBar.width + 20
                            anchors.topMargin: 10
                            width: 320
                            height: 40
                            color: Theme.colorSurface.light
                            radius: 4
                            border.color: Theme.colorSurface.border
                            border.width: 1
                            z: 100

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                spacing: 4

                                TextField {
                                    id: searchField
                                    Layout.fillWidth: true
                                    placeholderText: "Find in terminal..."
                                    color: "white"
                                    font.pixelSize: 13
                                    background: null
                                    focus: terminal.searchVisible

                                    onTextChanged: terminal.find(text)
                                    onAccepted: terminal.findNext()

                                    Keys.onPressed: event => {
                                        if (event.key === Qt.Key_Escape)
                                            terminal.searchVisible = false;
                                    }
                                }

                                Text {
                                    visible: terminal.searchMatchesCount > 0
                                    text: (terminal.currentMatchIndex + 1) + "/" + terminal.searchMatchesCount
                                    color: "#888"
                                    font.pixelSize: 11
                                }

                                Row {
                                    spacing: 2
                                    ToolButton {
                                        text: "↑"
                                        font.bold: true
                                        onClicked: terminal.findPrevious()
                                        Material.background: "transparent"
                                        width: 24
                                        height: 24
                                    }
                                    ToolButton {
                                        text: "↓"
                                        font.bold: true
                                        onClicked: terminal.findNext()
                                        Material.background: "transparent"
                                        width: 24
                                        height: 24
                                    }
                                    ToolButton {
                                        text: "✕"
                                        onClicked: terminal.searchVisible = false
                                        Material.background: "transparent"
                                        width: 24
                                        height: 24
                                    }
                                }
                            }
                        }

                        CScrollBar {
                            id: scrollBar
                            anchors.right: terminal.right
                            anchors.top: terminal.top
                            anchors.bottom: terminal.bottom

                            size: terminal.rows / Math.max(terminal.rows, terminal.scrollback + terminal.rows)
                            position: (terminal.scrollback - terminal.scrollOffset) / Math.max(1, terminal.scrollback + terminal.rows)

                            onPositionChanged: {
                                if (pressed) {
                                    terminal.scrollOffset = Math.round(terminal.scrollback - position * (terminal.scrollback + terminal.rows));
                                }
                            }
                        }

                        Menu {
                            id: terminalContextMenu
                            Material.theme: Material.Dark
                            Material.accent: Theme.colorPrimary.light

                            MenuItem {
                                text: "Copy"
                                enabled: terminal.hasSelection
                                onClicked: terminal.copy()
                            }

                            MenuItem {
                                text: "Paste"
                                onClicked: terminal.paste()
                            }

                            MenuSeparator {}

                            MenuItem {
                                text: "Select All"
                                onClicked: terminal.selectAll()
                            }

                            MenuItem {
                                text: "Clear Terminal"
                                onClicked: terminal.clearTerminal()
                            }

                            MenuSeparator {}

                            MenuItem {
                                text: "Find"
                                onClicked: terminal.searchVisible = true
                            }

                            MenuSeparator {
                                visible: terminal.hoveredUrl !== ""
                            }

                            MenuItem {
                                text: "Open Link"
                                visible: terminal.hoveredUrl !== ""
                                onClicked: Qt.openUrlExternally(terminal.hoveredUrl)
                            }
                        }
                    }
                }
            }
        }
    }
}
