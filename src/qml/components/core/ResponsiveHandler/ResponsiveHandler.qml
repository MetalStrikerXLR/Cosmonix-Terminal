pragma Singleton

import QtQuick

QtObject {
    id: root

    // Reference to the main app window (set from main.qml)
    property var appWindow: null

    readonly property int baseWidth: 1920
    readonly property int baseHeight: 1080

    ////////////////////////////////
    //--- Javascript Functions ---//
    ////////////////////////////////

    function initialize(targetWindow) {
        appWindow = targetWindow
    }

    function width(w) {
        if (!appWindow) {
            return w;
        }

        return appWindow.width * (w/baseWidth);
    }

    function height(h) {
        if (!appWindow) {
            return h;
        }

        return appWindow.height * (h/baseHeight);
    }

    function avg(a) {
        return Math.round((width(a) + height(a)) / 2);
    }

    function orientation() {
        return Screen.primaryOrientation
    }
}
