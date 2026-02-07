import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Core

Rectangle {
    id: root
    width: 64
    Layout.fillHeight: true
    color: Theme.colorBackground.dark
    border.color: Theme.colorSurface.border
    border.width: 1

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: 20
        anchors.bottomMargin: 20
        spacing: 20

        // Navigation Items
        NavigationItem {
            icon: "\uf120" // terminal
            label: "Sessions"
            active: NavigationManager.activePanelIndex === NavigationManager.panelSessions && NavigationManager.sidePanelVisible
            onClicked: NavigationManager.showPanel(NavigationManager.panelSessions)
        }

        NavigationItem {
            icon: "\uf02e" // bookmark
            label: "Bookmarks"
            active: NavigationManager.activePanelIndex === NavigationManager.panelBookmarks && NavigationManager.sidePanelVisible
            onClicked: NavigationManager.showPanel(NavigationManager.panelBookmarks)
        }

        NavigationItem {
            icon: "\uf07b" // folder/sftp
            label: "SFTP"
            active: NavigationManager.activePanelIndex === NavigationManager.panelSFTP && NavigationManager.sidePanelVisible
            onClicked: NavigationManager.showPanel(NavigationManager.panelSFTP)
        }

        Item {
            Layout.fillHeight: true
        }

        NavigationItem {
            icon: "\uf013" // cog/settings
            label: "Settings"
            active: NavigationManager.activePanelIndex === NavigationManager.panelSettings && NavigationManager.sidePanelVisible
            onClicked: NavigationManager.showPanel(NavigationManager.panelSettings)
        }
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

            Text {
                anchors.centerIn: parent
                text: item.icon
                font.family: "Font Awesome 6 Free"
                font.pixelSize: 20
                color: item.active ? Theme.colorPrimary.contrast : (mouseArea.containsMouse ? Theme.colorSurface.contrast : Theme.colorSurface.contrast)
                opacity: item.active || mouseArea.containsMouse ? 1.0 : 0.6
            }
        }

        MouseArea {
            id: mouseArea
            anchors.fill: parent
            hoverEnabled: true
            onClicked: item.clicked()

            ToolTip.visible: containsMouse
            ToolTip.text: item.label
            ToolTip.delay: 500
        }
    }
}
