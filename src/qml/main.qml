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

    Connections {
        target: SessionManager

        function onNotifyError(message) {
            Toaster.show(message);
        }

        function onNotifyInfo(message) {
            Toaster.show(message);
        }
    }

    ///////////////////////////
    //--- Global Dialogs ---//
    ///////////////////////////
    ConnectionDialog {
        id: connectionDialog
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        NavigationRail {
            id: navRail
        }

        SidePanel {
            id: sidePanel
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            ProtocolRail {}

            ProtocolView {
                Layout.fillWidth: true
                Layout.fillHeight: true
            }
        }
    }

    onClosing: function (close) {
        if (Qt.platform.os === "android") {}

        if (Qt.platform.os === "ios") {}
    }
}
