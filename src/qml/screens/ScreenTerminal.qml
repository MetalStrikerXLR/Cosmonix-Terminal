import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Core

Item {
    id: root
    property var session

    TerminalRenderer {
        id: terminal
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.topMargin: 10
        buffer: root.session ? root.session.buffer : null
        active: StackLayout.isCurrentItem

        StackLayout.onIsCurrentItemChanged: {
            if (StackLayout.isCurrentItem) {
                terminal.forceActiveFocus();
            }
        }

        onSendData: data => {
            if (root.session) {
                root.session.writeData(data);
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

        onBufferChanged: {
            if (buffer) {
                forceActiveFocus();
            }
        }
    }

    // // Focus border or other indicators
    // Rectangle {
    //     anchors.fill: parent
    //     color: "transparent"
    //     border.color: terminal.activeFocus ? Theme.colorPrimary.light : "transparent"
    //     border.width: 1
    //     opacity: 0.5
    //     z: 10
    // }

    // Context Menu
    Menu {
        id: terminalContextMenu

        MenuItem {
            text: "Copy"
            icon.source: "qrc:/Cosmonix/Assets/icons/actions/copy.svg"
            icon.color: Theme.colorSurface.contrast
            onTriggered: terminal.copy()
            enabled: terminal.hasSelection
        }
        MenuItem {
            text: "Paste"
            icon.source: "qrc:/Cosmonix/Assets/icons/actions/paste.svg"
            icon.color: Theme.colorSurface.contrast
            onTriggered: terminal.paste()
        }
        MenuSeparator {}
        MenuItem {
            text: "Select All"
            icon.source: "qrc:/Cosmonix/Assets/icons/actions/select-all.svg"
            icon.color: Theme.colorSurface.contrast
            onTriggered: terminal.selectAll()
        }
        MenuItem {
            text: "Clear Terminal"
            icon.source: "qrc:/Cosmonix/Assets/icons/actions/clear.svg"
            icon.color: Theme.colorSurface.contrast
            onTriggered: terminal.clearTerminal()
        }
    }

    // Search Overlay
    Rectangle {
        id: searchOverlay
        visible: terminal.searchVisible
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 10
        width: 350
        height: 50
        color: Theme.colorSurface.light
        radius: 8
        border.color: Theme.colorSurface.border
        border.width: 1
        z: 100

        RowLayout {
            anchors.fill: parent
            anchors.margins: 5
            spacing: 10

            CInput {
                id: searchField
                placeholder: "Search..."
                Layout.fillWidth: true
                Layout.preferredHeight: 35
                onAccepted: terminal.findNext()
            }

            Text {
                text: terminal.searchMatchesCount > 0 ? (terminal.currentMatchIndex + 1) + "/" + terminal.searchMatchesCount : "0/0"
                color: Theme.colorSurface.contrast
                font.pixelSize: 12
            }

            ToolButton {
                // text: "\uf062" // arrow-up
                // font.family: "Font Awesome 6 Free"
                contentItem: Item {
                    CIcon {
                        anchors.centerIn: parent
                        source: "qrc:/Cosmonix/Assets/icons/actions/arrow-up.svg"
                        width: 16
                        height: 16
                        color: Theme.colorSurface.contrast
                    }
                }
                onClicked: terminal.findPrevious()
            }

            ToolButton {
                // text: "\uf063" // arrow-down
                // font.family: "Font Awesome 6 Free"
                contentItem: Item {
                    CIcon {
                        anchors.centerIn: parent
                        source: "qrc:/Cosmonix/Assets/icons/actions/arrow-down.svg"
                        width: 16
                        height: 16
                        color: Theme.colorSurface.contrast
                    }
                }
                onClicked: terminal.findNext()
            }

            ToolButton {
                // text: "\uf00d" // times
                // font.family: "Font Awesome 6 Free"
                contentItem: Item {
                    CIcon {
                        anchors.centerIn: parent
                        source: "qrc:/Cosmonix/Assets/icons/actions/close.svg"
                        width: 16
                        height: 16
                        color: Theme.colorSurface.contrast
                    }
                }
                onClicked: terminal.searchVisible = false
            }
        }
    }

    Shortcut {
        sequence: "Ctrl+F"
        onActivated: terminal.searchVisible = !terminal.searchVisible
    }
}
