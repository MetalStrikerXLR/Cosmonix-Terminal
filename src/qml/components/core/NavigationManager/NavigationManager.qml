pragma Singleton

import QtQuick

QtObject {
    id: nav

    // Reference to the main StackView (set from main.qml)
    property var stackView: null

    readonly property int depth: stackView ? stackView.depth : 0
    readonly property var currentItem: stackView ? stackView.currentItem : null
    readonly property string currentScreen: currentItem ? currentItem.objectName : ""

    //////////////////////////
    //--- Route Registry ---//
    //////////////////////////

    readonly property var routes: ({
       "home": "qrc:/Cosmonix/Components/screens/ScreenHome.qml",
   })

    ///////////////////////////
    //--- Core Navigation ---//
    ///////////////////////////

    function initialize(targetStackView) {
        stackView = targetStackView
    }

    function push(routeName, params) {
        if (!stackView) {
            console.error("NavigationManager: stackView not set")
            return
        }

        var route = routes[routeName]
        if (!route) {
            console.error("NavigationManager: Unknown route:", routeName)
            return
        }

        if (params) {
            stackView.push(route, params)
        }
        else {
            stackView.push(route)
        }

        console.log("NavigationManager: Pushed", routeName, params ? JSON.stringify(params) : "")
    }

    function pop() {
        if (!stackView || stackView.depth <= 1) {
            return
        }

        stackView.pop()
        console.log("NavigationManager: Popped to", currentScreen)
    }

    function popToRoot() {
        if (!stackView) {
            return
        }

        stackView.pop(null)
        console.log("NavigationManager: Popped to root")
    }

    function replace(routeName, params) {
        if (!stackView)
            return

        var route = routes[routeName]
        if (!route) {
            console.error("NavigationManager: Unknown route:", routeName)
            return
        }

        if (params) {
            stackView.replace(route, params)
        }
        else {
            stackView.replace(route)
        }
    }

    ///////////////////////////////
    //--- Semantic Navigation ---//
    ///////////////////////////////

    function goToHome() {
        popToRoot()
        push("home")
    }

    function popToHome() {
        if (!stackView) {
            return
        }

        while (stackView.depth > 1 && currentScreen !== "HomeScreen") {
            stackView.pop()
        }
    }
}
