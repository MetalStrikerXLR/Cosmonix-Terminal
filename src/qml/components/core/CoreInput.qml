import QtQuick
import QtQuick.Controls.Material

Item {
    id: root
    implicitWidth: 300
    implicitHeight: 60

    property alias text: input.text
    property alias placeholder: placeholderText.text
    property alias label: labelText.text
    property alias inputItem: input
    property bool isPassword: false

    signal accepted

    Column {
        anchors.fill: parent
        spacing: 4

        Text {
            id: labelText
            color: Theme.colorSurface.contrast
            font.pixelSize: 12
            font.family: Theme.primaryFont
        }

        Rectangle {
            width: parent.width
            height: 40
            color: Theme.colorBackground.light
            radius: 4

            border {
                color: input.activeFocus ? Theme.colorPrimary.light : Theme.colorSurface.border
                width: 1
            }

            TextInput {
                id: input
                anchors.fill: parent
                color: Theme.colorBackground.contrast
                font.family: Theme.primaryFont
                verticalAlignment: TextInput.AlignVCenter
                echoMode: root.isPassword ? TextInput.Password : TextInput.Normal
                selectByMouse: true
                selectionColor: Theme.colorPrimary.dark
                activeFocusOnTab: true

                anchors {
                    margins: 8
                }

                onAccepted: root.accepted()

                Text {
                    id: placeholderText
                    anchors.fill: parent
                    color: Theme.colorSurface.contrast
                    font: input.font
                    verticalAlignment: input.verticalAlignment
                    visible: !input.text && !input.activeFocus
                }
            }
        }
    }
}
