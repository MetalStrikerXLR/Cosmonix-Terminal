import QtQuick
import QtQuick.Controls
import Cosmonix.Components

ScrollBar {
    id: control

    opacity: 1.0

    contentItem: Rectangle {
        id: thumb
        implicitWidth: 8
        implicitHeight: 100
        radius: width / 2
        color: Theme.colorSurface.border

        // Slightly highlight when hovered or pressed
        states: [
            State {
                name: "active"
                when: control.pressed || control.hovered
                PropertyChanges {
                    target: thumb
                    color: Theme.colorPrimary.light
                }
            }
        ]

        Behavior on color {
            ColorAnimation {
                duration: Theme.animFast
            }
        }
    }

    background: Rectangle {
        implicitWidth: 12
        color: "transparent"
    }
}
