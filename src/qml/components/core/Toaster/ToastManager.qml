pragma Singleton

import QtQuick

Column {
    id: root
    z: Infinity
    spacing: 5

    property var appWindow: null
    parent: appWindow ? appWindow.contentItem : null

    anchors {
        horizontalCenter: parent ? parent.horizontalCenter : undefined
        bottom: parent ? parent.bottom : undefined
        bottomMargin: parent ? parent.height * 0.1 : 0
    }

    property int activeToasts: 0
    property var toastComponent: Qt.createComponent("Toast.qml")

    ////////////////////////////////
    //--- Javascript Functions ---//
    ////////////////////////////////

    function show(text, duration){
        var toast = toastComponent.createObject(root);
        toast.selfDestroying = true;
        toast.maxTextWidth = parent.width * 0.9;
        toast.show(text, duration);
        root.activeToasts += 1
    }

    function initialize(targetWindow) {
        appWindow = targetWindow
    }
}
