import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Core

ApplicationWindow {
    id: rootWindow
    title: qsTr("Cosmonix (" + rootWindow.width + "x" + rootWindow.height + ")")
    color: Theme.colorSurface.dark
    width: 1400
    height: 900
    visible: true
    visibility: Qt.platform.os === "android" ? Window.FullScreen : Window.Windowed

    Material.theme: Material.Dark
    Material.accent: Material.Blue

    Component.onCompleted: {

        ////////////////////////////////////
        //--- Singleton QML Components ---//
        ////////////////////////////////////

        Permissions.initialize();
        Toaster.initialize(rootWindow);
    }

    ///////////////////////
    //--- View Layout ---//
    ///////////////////////

    NavigationBar {
        id: navBar

        anchors {
            top: parent.top
            bottom: parent.bottom
            left: parent.left
        }
    }

    SidePanel {
        id: sidePanel

        anchors {
            top: parent.top
            bottom: parent.bottom
            left: navBar.right
        }
    }

    QuickConnectBar {
        id: quickConBar

        anchors {
            top: parent.top
            left: sidePanel.right
            right: parent.right
        }
    }

    SessionView {
        id: sessionView

        anchors {
            top: quickConBar.bottom
            bottom: parent.bottom
            left: sidePanel.right
            right: parent.right
        }
    }

    /////////////////////////
    //--- Global Popups ---//
    /////////////////////////

    PopupConnections { id: connectionDialog }
    PopupSettings { id: settingsPopup }

    ///////////////////////
    //--- Connections ---//
    ///////////////////////

    Connections {
        target: SessionManager

        function onNotifyError(message) {
            Toaster.show(message);
        }

        function onNotifyInfo(message) {
            Toaster.show(message);
        }
    }

    onClosing: function (close) {
        if (Qt.platform.os === "android") {}

        if (Qt.platform.os === "ios") {}
    }
}
