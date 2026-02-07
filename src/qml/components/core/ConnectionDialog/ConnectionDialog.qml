import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import Cosmonix.Components
import Cosmonix.Modules.Core

Popup {
    id: root
    x: (parent.width - width) / 2
    y: (parent.height - height) / 2
    width: Resp.width(400)
    height: content.implicitHeight + Resp.height(40)
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        color: Theme.colorSurface.light
        border.color: Theme.colorSurface.border
        border.width: 1
        radius: 8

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

    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: Resp.avg(20)
        spacing: Resp.height(16)

        Text {
            text: "New SSH Connection"
            color: Theme.colorBackground.contrast
            font.pixelSize: Resp.avg(20)
            font.bold: true
            Layout.bottomMargin: Resp.height(10)
        }

        CInput {
            id: nameInput
            label: "Session Name"
            placeholder: "e.g. My Server"
            Layout.fillWidth: true
        }

        RowLayout {
            spacing: Resp.width(10)
            CInput {
                id: hostInput
                label: "Host"
                placeholder: "127.0.0.1"
                Layout.fillWidth: true
            }
            CInput {
                id: portInput
                label: "Port"
                text: "22"
                implicitWidth: Resp.width(80)
            }
        }

        CInput {
            id: userInput
            label: "Username"
            placeholder: "root"
            Layout.fillWidth: true
        }

        CInput {
            id: passInput
            label: "Password"
            placeholder: "••••••••"
            isPassword: true
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.topMargin: Resp.height(10)
            Layout.fillWidth: true
            spacing: Resp.width(10)

            Item {
                Layout.fillWidth: true
            }

            CButton {
                text: "Cancel"
                primary: false
                onClicked: root.close()
            }

            CButton {
                text: "Connect"
                enabled: hostInput.text.length > 0 && userInput.text.length > 0
                onClicked: {
                    SessionManager.createSession("ssh", {
                        "name": nameInput.text || hostInput.text,
                        "host": hostInput.text,
                        "port": parseInt(portInput.text),
                        "user": userInput.text,
                        "password": passInput.text
                    });
                    root.close();
                }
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
