import QtQuick
import QtQuick.Controls.Material

Button {
    id: control
    implicitWidth: 120
    implicitHeight: 40
    
    property bool primary: true
    
    contentItem: Text {
        text: control.text
        font: control.font
        color: control.primary ? Theme.colorPrimary.contrast : Theme.colorBackground.contrast
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    
    background: Rectangle {
        implicitWidth: 100
        implicitHeight: 40
        opacity: enabled ? 1 : 0.3
        color: control.down ? (control.primary ? Theme.colorPrimary.dark : Theme.colorSurface.dark) : (control.hovered ? (control.primary ? Qt.lighter(Theme.colorPrimary.light, 1.1) : Theme.colorSurface.light) : (control.primary ? Theme.colorPrimary.light : "transparent"))
        radius: 4

        border {
            color: control.primary ? "transparent" : Theme.colorSurface.border
            width: 1
        }
        
        Behavior on color {
            ColorAnimation { duration: Theme.animFast }
        }
    }
}
