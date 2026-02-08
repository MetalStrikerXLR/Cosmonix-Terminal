import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Material

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Core

Rectangle {
    id: root
    width: 64
    Layout.fillHeight: true
    color: Theme.colorBackground.dark
    border.color: Theme.colorBackground.dark
    border.width: 1

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: 20
        anchors.bottomMargin: 20
        spacing: 20

        // Application Logo
        Image {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 60
            Layout.preferredHeight: 60
            Layout.topMargin: -10
            source: "qrc:/Cosmonix/Assets/images/logo.png"
            mipmap: true
            fillMode: Image.PreserveAspectFit
        }

        // Seperator
        Rectangle {
            Layout.preferredHeight: 2
            Layout.preferredWidth: 40
            Layout.topMargin: -10
            Layout.alignment: Qt.AlignCenter
            color: Theme.colorSurface.border
        }

        // Navigation Items
        NavigationItem {
            icon: "terminal"
            label: "Sessions"
            active: NavigationManager.activePanelIndex === NavigationManager.panelSessions && NavigationManager.sidePanelVisible
            onClicked: NavigationManager.showPanel(NavigationManager.panelSessions)
        }

        NavigationItem {
            icon: "bookmark"
            label: "Bookmarks"
            active: NavigationManager.activePanelIndex === NavigationManager.panelBookmarks && NavigationManager.sidePanelVisible
            onClicked: NavigationManager.showPanel(NavigationManager.panelBookmarks)
        }

        NavigationItem {
            icon: "folder-network"
            label: "SFTP"
            visible: SessionManager.hasActiveSSHSession
            active: NavigationManager.activePanelIndex === NavigationManager.panelSFTP && NavigationManager.sidePanelVisible
            onClicked: NavigationManager.showPanel(NavigationManager.panelSFTP)
        }

        Item {
            Layout.fillHeight: true
        }

        NavigationItem {
            icon: "settings"
            label: "Settings"
            active: false // Settings is modal, not a panel state
            onClicked: settingsPopup.open()
        }
    }

    SettingsPopup {
        id: settingsPopup
    }

    // Sub-component for navigation items
    component NavigationItem: Item {
        id: item
        property string icon: ""
        property string label: ""
        property bool active: false
        signal clicked

        Layout.alignment: Qt.AlignHCenter
        Layout.preferredWidth: 48
        Layout.preferredHeight: 48

        Rectangle {
            anchors.fill: parent
            radius: 8
            color: item.active ? Theme.colorPrimary.light : (mouseArea.containsMouse ? Theme.colorSurface.light : "transparent")

            Behavior on color {
                ColorAnimation {
                    duration: 150
                }
            }

            CIcon {
                anchors.centerIn: parent
                source: "qrc:/Cosmonix/Assets/icons/navigation/" + item.icon + ".svg"
                width: 24
                height: 24
                color: item.active ? Theme.colorPrimary.contrast : (mouseArea.containsMouse ? Theme.colorSurface.contrast : Theme.colorBackground.contrast)
                opacity: item.active || mouseArea.containsMouse ? 1.0 : 0.8
            }
        }

        MouseArea {
            id: mouseArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: item.clicked()

            ToolTip.visible: containsMouse
            ToolTip.text: item.label
            ToolTip.delay: 500
        }
    }
}
