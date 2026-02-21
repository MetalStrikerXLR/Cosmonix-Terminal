import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Core

Popup {
    id: root
    width: 400
    height: content.implicitHeight + 40
    x: (parent.width - width) / 2
    y: (parent.height - height) / 2
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    anchors {
        centerIn: Overlay.overlay
    }


    background: Rectangle {
        color: Theme.colorSurface.light
        radius: 12

        border {
            color: Theme.colorSurface.border
            width: 1
        }

        // Shadow effect
        Rectangle {
            color: "black"
            opacity: 0.2
            z: -1
            radius: 12

            anchors {
                fill: parent
                margins: -4
            }
        }
    }

    Overlay.modal: Rectangle {
        color: Theme.colorBackground.dark
        opacity: 0.8

        Behavior on opacity {
            NumberAnimation { duration: Theme.animNormal }
        }
    }

    contentItem: ColumnLayout {
        id: content
        spacing: 16

        anchors {
            fill: parent
            margins: 20
        }

        Text {
            text: "New SSH Connection"
            color: Theme.colorBackground.contrast
            font.pixelSize: 20
            font.bold: true

            Layout.bottomMargin: 10
        }

        CoreInput {
            id: nameInput
            label: "Session Name"
            placeholder: "e.g. My Server"
            KeyNavigation.tab: hostInput.inputItem

            Layout.fillWidth: true
        }

        RowLayout {
            spacing: 10

            CoreInput {
                id: hostInput
                label: "Host"
                text: "127.0.0.1"
                placeholder: "127.0.0.1"
                KeyNavigation.tab: portInput.inputItem

                Layout.fillWidth: true
            }

            CoreInput {
                id: portInput
                implicitWidth: 80
                label: "Port"
                text: "22"
                KeyNavigation.tab: userInput.inputItem
            }
        }

        CoreInput {
            id: userInput
            label: "Username"
            placeholder: "root"
            KeyNavigation.tab: passInput.inputItem

            Layout.fillWidth: true
        }

        CoreInput {
            id: passInput
            label: "Password"
            placeholder: "••••••••"
            isPassword: true
            KeyNavigation.tab: connectBtn

            Layout.fillWidth: true

            onAccepted: connectBtn.clicked()
        }

        RowLayout {
            spacing: 10

            Layout.topMargin: 10
            Layout.fillWidth: true

            Item {
                Layout.fillWidth: true
            }

            CoreButton {
                text: "Cancel"
                primary: false
                onClicked: root.close()
            }

            CoreButton {
                id: connectBtn
                text: "Connect"
                enabled: hostInput.text.length > 0 && (userInput.text.length > 0 || userInput.placeholder.length > 0)

                onClicked: {
                    SessionManager.createSession("ssh", {
                                                     "name": nameInput.text || hostInput.text || "Local Server",
                                                     "host": hostInput.text || "127.0.0.1",
                                                     "port": parseInt(portInput.text) || 22,
                                                     "user": userInput.text || "root",
                                                     "password": passInput.text
                                                 });
                    root.close();
                }
            }
        }
    }

    onOpened: hostInput.inputItem.forceActiveFocus()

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
