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

    anchors.centerIn: Overlay.overlay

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
        id: content
        anchors.fill: parent
        anchors.margins: 20
        spacing: 16

        Text {
            text: "New SSH Connection"
            color: Theme.colorBackground.contrast
            font.pixelSize: 20
            font.bold: true
            Layout.bottomMargin: 10
        }

        CInput {
            id: nameInput
            label: "Session Name"
            placeholder: "e.g. My Server"
            Layout.fillWidth: true
            KeyNavigation.tab: hostInput.inputItem
        }

        RowLayout {
            spacing: 10
            CInput {
                id: hostInput
                label: "Host"
                text: "127.0.0.1"
                placeholder: "127.0.0.1"
                Layout.fillWidth: true
                KeyNavigation.tab: portInput.inputItem
            }
            CInput {
                id: portInput
                label: "Port"
                text: "22"
                implicitWidth: 80
                KeyNavigation.tab: userInput.inputItem
            }
        }

        CInput {
            id: userInput
            label: "Username"
            placeholder: "root"
            Layout.fillWidth: true
            KeyNavigation.tab: passInput.inputItem
        }

        CInput {
            id: passInput
            label: "Password"
            placeholder: "••••••••"
            isPassword: true
            Layout.fillWidth: true
            KeyNavigation.tab: connectBtn
            onAccepted: connectBtn.clicked()
        }

        RowLayout {
            Layout.topMargin: 10
            Layout.fillWidth: true
            spacing: 10

            Item {
                Layout.fillWidth: true
            }

            CButton {
                text: "Cancel"
                primary: false
                onClicked: root.close()
            }

            CButton {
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
