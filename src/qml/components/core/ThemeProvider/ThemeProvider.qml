pragma Singleton

import QtQuick

Item {
    id: root

    property bool darkMode: true // Default to dark for terminal

    // Color Palettes
    property alias colorPrimary: primary
    property alias colorSecondary: secondary
    property alias colorBackground: background
    property alias colorSurface: surface
    property alias colorError: error
    property alias colorSuccess: success
    property alias colorWarning: warning

    // Fonts
    property string primaryFont: "Inter"
    property string monoFont: "JetBrains Mono, Courier New"

    QtObject {
        id: primary
        readonly property color light: "#58A6FF"
        readonly property color dark: "#1F6FEB"
        readonly property color contrast: "#FFFFFF"
    }

    QtObject {
        id: secondary
        readonly property color light: "#30363D"
        readonly property color dark: "#21262d"
        readonly property color contrast: "#C9D1D9"
    }

    QtObject {
        id: background
        readonly property color light: "#0D1117"
        readonly property color dark: "#010409"
        readonly property color contrast: "#C9D1D9"
    }

    QtObject {
        id: surface
        readonly property color light: "#161B22"
        readonly property color dark: "#0D1117"
        readonly property color contrast: "#8B949E"
        readonly property color highlight: "#58A6FF"
        readonly property color border: "#30363D"
    }

    QtObject {
        id: error
        readonly property color light: "#F85149"
        readonly property color dark: "#DA3633"
        readonly property color contrast: "#FFFFFF"
    }

    QtObject {
        id: success
        readonly property color light: "#3FB950"
        readonly property color dark: "#238636"
        readonly property color contrast: "#FFFFFF"
    }

    QtObject {
        id: warning
        readonly property color light: "#D29922"
        readonly property color dark: "#9E6A03"
        readonly property color contrast: "#000000"
    }

    // Animation Timings
    readonly property int animFast: 150
    readonly property int animNormal: 300
    readonly property int animSlow: 500
}
