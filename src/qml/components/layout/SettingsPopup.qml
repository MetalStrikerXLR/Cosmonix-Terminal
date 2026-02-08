import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Core

Popup {
    id: root
    width: 600
    height: 500
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    anchors.centerIn: Overlay.overlay

    // Styling
    background: Rectangle {
        color: Theme.colorSurface.light
        border.color: Theme.colorSurface.border
        border.width: 1
        radius: 12

        // Shadow effect
        Rectangle {
            anchors.fill: parent
            anchors.margins: -4
            color: "black"
            opacity: 0.2
            z: -1
            radius: 12
        }
    }

    Overlay.modal: Rectangle {
        color: Theme.colorBackground.dark
        opacity: 0.8

        Behavior on opacity {
            NumberAnimation {
                duration: Theme.animNormal
            }
        }
    }

    contentItem: ColumnLayout {
        spacing: 20

        // Header
        RowLayout {
            Layout.fillWidth: true

            Text {
                text: "Settings"
                font.family: Theme.primaryFont
                font.pixelSize: 20
                font.bold: true
                color: Theme.colorSurface.contrast
                Layout.fillWidth: true
            }

            CButton {
                text: "Close"
                onClicked: root.close()
                Layout.preferredWidth: 80
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.colorSurface.border
        }

        // Content Area (Placeholder)
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Text {
                anchors.centerIn: parent
                text: "Application Settings Implementation Pending"
                color: Theme.colorSurface.contrast
                opacity: 0.6
                font.family: Theme.primaryFont
            }
        }
    }

    enter: Transition {
        NumberAnimation {
            property: "opacity"
            from: 0.0
            to: 1.0
            duration: Theme.animNormal
        }
        NumberAnimation {
            property: "scale"
            from: 0.9
            to: 1.0
            duration: Theme.animNormal
            easing.type: Easing.OutBack
        }
    }

    exit: Transition {
        NumberAnimation {
            property: "opacity"
            from: 1.0
            to: 0.0
            duration: Theme.animFast
        }
        NumberAnimation {
            property: "scale"
            from: 1.0
            to: 0.9
            duration: Theme.animFast
        }
    }
}
