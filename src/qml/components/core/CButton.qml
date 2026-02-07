import QtQuick
import QtQuick.Controls

Button {
    id: control
    implicitWidth: Resp.width(120)
    implicitHeight: Resp.height(40)

    property bool primary: true

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.primary ? Theme.colorPrimary.contrast : Theme.colorBackground.contrast
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        implicitWidth: 100
        implicitHeight: 40
        opacity: enabled ? 1 : 0.3
        color: control.down ? (control.primary ? Theme.colorPrimary.dark : Theme.colorSurface.dark) : (control.hovered ? (control.primary ? Qt.lighter(Theme.colorPrimary.light, 1.1) : Theme.colorSurface.light) : (control.primary ? Theme.colorPrimary.light : "transparent"))
        border.color: control.primary ? "transparent" : Theme.colorSurface.border
        border.width: 1
        radius: 4

        Behavior on color {
            ColorAnimation {
                duration: Theme.animFast
            }
        }
    }
}
