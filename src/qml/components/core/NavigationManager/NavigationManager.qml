pragma Singleton

import QtQuick

QtObject {
    id: nav

    // Panel Indices
    readonly property int panelSessions: 0
    readonly property int panelBookmarks: 1
    readonly property int panelSFTP: 2
    readonly property int panelSettings: 3

    // Active State
    property int activePanelIndex: panelSessions
    property bool sidePanelVisible: true

    function showPanel(index) {
        if (activePanelIndex === index) {
            sidePanelVisible = !sidePanelVisible
        } else {
            activePanelIndex = index
            sidePanelVisible = true
        }
        console.log("NavigationManager: Switching to panel", index, "Visibility:", sidePanelVisible)
    }

    function hidePanel() {
        sidePanelVisible = false
    }

    // Helper for QML bindings
    function isActive(index) {
        return activePanelIndex === index && sidePanelVisible
    }
}
