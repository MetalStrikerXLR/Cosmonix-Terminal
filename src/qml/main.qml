import QtQuick
import QtQuick.Window
import QtQuick.Controls

import Cosmonix.Components
import Cosmonix.Modules.Core

ApplicationWindow {
    id: rootWindow
    title: qsTr("Cosmonix (" + rootWindow.width + "x" + rootWindow.height + ")")
    color: "#000000"
    width: 1920
    height: 1080
    visible: true
    visibility: Qt.platform.os === "android" ? Window.FullScreen : Window.Windowed

    Component.onCompleted: {

        ////////////////////////////////////
        //--- Singleton QML Components ---//
        ////////////////////////////////////

        Permissions.initialize();
        Resp.initialize(rootWindow);
        Toaster.initialize(rootWindow);
        NavigationManager.initialize(mainStackView);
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

    /////////////////////////////////
    //--- App UI and Navigation ---//
    /////////////////////////////////

    StackView {
        id: mainStackView
        initialItem: NavigationManager.routes["home"]
        anchors.fill: parent
    }

    onClosing: function (close) {
        if (Qt.platform.os === "android") {}

        if (Qt.platform.os === "ios") {}
    }
}
