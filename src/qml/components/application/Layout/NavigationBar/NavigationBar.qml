import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Material

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Core

Rectangle {
    id: root
    width: 64
    color: Theme.colorBackground.dark

    border {
        color: Theme.colorBackground.dark
        width: 1
    }

    ColumnLayout {
        spacing: 20

        anchors {
            fill: parent
            topMargin: 20
            bottomMargin: 20
        }

        // Application Logo
        Image {
            source: "qrc:/Cosmonix/Assets/images/logo.png"
            mipmap: true
            fillMode: Image.PreserveAspectFit

            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 60
            Layout.preferredHeight: 60
            Layout.topMargin: -10
        }

        // Seperator
        Rectangle {
            color: Theme.colorSurface.border

            Layout.preferredHeight: 2
            Layout.preferredWidth: 40
            Layout.topMargin: -10
            Layout.alignment: Qt.AlignCenter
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
}
