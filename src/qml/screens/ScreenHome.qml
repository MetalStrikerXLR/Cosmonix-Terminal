pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import Cosmonix.Components

Rectangle {
    id: root
    color: Theme.colorBackground.light

    RowLayout {
        anchors.fill: parent
        spacing: 0

        ///////////////////////
        //--- Side Rail ---//
        ///////////////////////
        Rectangle {
            id: sideRail
            Layout.fillHeight: true
            Layout.preferredWidth: Resp.width(64)
            color: Theme.colorBackground.dark
            border.color: Theme.colorSurface.border
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.topMargin: Resp.height(20)
                spacing: Resp.height(20)

                // Placeholder for Icons
                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: Resp.width(40)
                    Layout.preferredHeight: Layout.preferredWidth
                    radius: 4
                    color: Theme.colorPrimary.light
                }
                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: Resp.width(40)
                    Layout.preferredHeight: Layout.preferredWidth
                    radius: 4
                    color: Theme.colorSurface.light
                }
                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: Resp.width(40)
                    Layout.preferredHeight: Layout.preferredWidth
                    radius: 4
                    color: Theme.colorSurface.light
                }

                Item {
                    Layout.fillHeight: true
                }

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: Resp.width(40)
                    Layout.preferredHeight: Layout.preferredWidth
                    radius: 4
                    color: Theme.colorSurface.light
                    Layout.bottomMargin: Resp.height(20)
                }
            }
        }

        /////////////////////////////
        //--- Session Side Panel ---//
        /////////////////////////////
        Rectangle {
            id: sidePanel
            Layout.fillHeight: true
            Layout.preferredWidth: Resp.width(300)
            color: Theme.colorSurface.light
            border.color: Theme.colorSurface.border
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Resp.avg(15)

                Text {
                    text: "SESSIONS"
                    color: Theme.colorBackground.contrast
                    font.bold: true
                    font.pixelSize: Resp.avg(14)
                }

                ListView {
                    id: sessionListView
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: ListModel {
                        ListElement {
                            name: "Local Terminal"
                        }
                        ListElement {
                            name: "Remote SSH"
                        }
                        ListElement {
                            name: "Serial COM1"
                        }
                    }
                    delegate: ItemDelegate {
                        id: sessionDelegate
                        width: sessionListView.width
                        height: Resp.height(40)

                        required property string name

                        contentItem: Text {
                            text: name
                            color: Theme.colorSurface.contrast
                            verticalAlignment: Text.AlignVCenter
                        }

                        background: Rectangle {
                            color: sessionDelegate.hovered ? Theme.colorBackground.light : "transparent"
                            radius: 4
                        }
                    }
                }
            }
        }

        //////////////////////////
        //--- Main Workspace ---//
        //////////////////////////
        Rectangle {
            id: mainWorkspace
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.colorBackground.light

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // Tab Bar
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Resp.height(40)
                    color: Theme.colorBackground.dark

                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: Resp.width(10)
                        spacing: Resp.width(2)

                        // Placeholder Tab
                        Rectangle {
                            width: Resp.width(150)
                            height: parent.height
                            color: Theme.colorBackground.light
                            border.color: Theme.colorSurface.border

                            Text {
                                anchors.centerIn: parent
                                text: "Terminal 1"
                                color: Theme.colorPrimary.light
                            }
                        }
                    }
                }

                // Terminal View Placeholder
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: "black"

                    Text {
                        anchors.centerIn: parent
                        text: "Terminal Rendering Engine Ready..."
                        color: "#00FF00"
                        font.family: Theme.monoFont
                    }
                }
            }
        }
    }
}
