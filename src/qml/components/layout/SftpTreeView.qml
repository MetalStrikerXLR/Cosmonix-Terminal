pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Dialogs
import QtCore

import Cosmonix.Assets
import Cosmonix.Components
import Cosmonix.Modules.Plugins
import Cosmonix.Modules.Core

Item {
    id: root

    property var session: SessionManager.activeSession
    property bool isActive: root.session && root.session.sftpClient !== undefined && root.session.sftpClient !== null

    Connections {
        target: root.isActive ? root.session.sftpClient : null
        function onRequestOverwrite(localPath, remotePath) {
            overwriteDialog.localPath = localPath;
            overwriteDialog.remotePath = remotePath;
            overwriteDialog.open();
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        visible: root.isActive

        //--- Tool Bar ---//
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            Layout.topMargin: 4
            spacing: 8

            Rectangle {
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
                radius: 4
                color: upMouseArea.containsMouse ? Theme.colorSurface.light : "transparent"
                opacity: sftpModel.currentPath !== "/" ? 1.0 : 0.4

                CIcon {
                    anchors.centerIn: parent
                    source: "qrc:/Cosmonix/Assets/icons/actions/arrow-up.svg"
                    width: 16
                    height: 16
                    color: Theme.colorSurface.contrast
                }

                MouseArea {
                    id: upMouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    enabled: sftpModel.currentPath !== "/"
                    onClicked: sftpModel.navigateUp()
                }
            }

            Rectangle {
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
                radius: 4
                color: refreshMouseArea.containsMouse ? Theme.colorSurface.light : "transparent"

                CIcon {
                    anchors.centerIn: parent
                    source: "qrc:/Cosmonix/Assets/icons/actions/refresh.svg"
                    width: 16
                    height: 16
                    color: Theme.colorSurface.contrast
                }

                MouseArea {
                    id: refreshMouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: sftpModel.refresh()
                }
            }

            Item {
                Layout.fillWidth: true
            }
        }

        //--- Current Path ---//
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 28
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            color: Theme.colorSurface.dark
            radius: 4

            Text {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                verticalAlignment: Text.AlignVCenter
                text: sftpModel.currentPath || "/"
                color: Theme.colorSurface.contrast
                font.family: Theme.primaryFont
                font.pixelSize: 11
                elide: Text.ElideMiddle
                opacity: 0.8
            }
        }

        //--- File List ---//
        ListView {
            id: listView
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 4
            clip: true

            model: SftpFileModel {
                id: sftpModel
                client: root.isActive ? root.session.sftpClient : null
            }

            delegate: Item {
                id: delegateRoot
                width: listView.width
                height: 32

                required property int index
                required property var model

                Rectangle {
                    anchors.fill: parent
                    color: mouseArea.containsMouse ? Theme.colorSurface.border : "transparent"
                    radius: 4
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 8
                    spacing: 8

                    // Icon
                    CIcon {
                        source: delegateRoot.model.isDir ? "qrc:/Cosmonix/Assets/icons/navigation/folder-network.svg" : "qrc:/Cosmonix/Assets/icons/protocol/sftp.svg"
                        Layout.preferredWidth: 16
                        Layout.preferredHeight: 16
                        color: delegateRoot.model.isDir ? Theme.colorPrimary.light : Theme.colorSurface.contrast
                    }

                    // Name
                    Text {
                        text: delegateRoot.model.name
                        color: Theme.colorSurface.contrast
                        font.family: Theme.primaryFont
                        font.pixelSize: 12
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }

                    // Size (for files only)
                    Text {
                        visible: !delegateRoot.model.isDir && delegateRoot.model.name !== ".."
                        text: formatSize(delegateRoot.model.size)
                        color: Theme.colorSurface.contrast
                        font.family: Theme.primaryFont
                        font.pixelSize: 10
                        opacity: 0.6

                        function formatSize(bytes) {
                            if (bytes < 1024)
                                return bytes + " B";
                            if (bytes < 1024 * 1024)
                                return (bytes / 1024).toFixed(1) + " KB";
                            if (bytes < 1024 * 1024 * 1024)
                                return (bytes / (1024 * 1024)).toFixed(1) + " MB";
                            return (bytes / (1024 * 1024 * 1024)).toFixed(1) + " GB";
                        }
                    }
                }

                MouseArea {
                    id: mouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    onClicked: mouse => {
                        if (mouse.button === Qt.RightButton && delegateRoot.model.name !== "..") {
                            contextMenu.currentPath = delegateRoot.model.path;
                            contextMenu.currentIsDir = delegateRoot.model.isDir;
                            contextMenu.popup();
                        }
                    }
                    onDoubleClicked: {
                        if (delegateRoot.model.name === "..") {
                            sftpModel.navigateUp();
                        } else if (delegateRoot.model.isDir) {
                            sftpModel.navigateTo(delegateRoot.model.path);
                        } else {
                            sftpModel.client.openInEditor(delegateRoot.model.path);
                        }
                    }
                }

                DropArea {
                    anchors.fill: parent
                    enabled: delegateRoot.model.isDir && delegateRoot.model.name !== ".."
                    onDropped: drop => {
                        if (drop.hasUrls) {
                            for (var i = 0; i < drop.urls.length; i++) {
                                var localPath = drop.urls[i].toString().replace("file://", "");
                                if (Qt.platform.os === "windows" && localPath.startsWith("/"))
                                    localPath = localPath.substring(1);

                                var fileName = localPath.split('/').pop();
                                var remoteTarget = delegateRoot.model.path + "/" + fileName;
                                sftpModel.client.uploadFile(localPath, remoteTarget);
                            }
                        }
                    }
                }
            }

            // Loading indicator
            BusyIndicator {
                anchors.centerIn: parent
                running: sftpModel.loading
                visible: running
            }
        }
    }

    CenterPlaceholder {
        anchors.fill: parent
        text: "Requires active SSH session"
        visible: !root.isActive
    }

    component CenterPlaceholder: Item {
        property string text: ""
        Text {
            anchors.centerIn: parent
            text: parent.text
            color: Theme.colorSurface.contrast
            opacity: 0.5
            font.pixelSize: 12
        }
    }

    // Helper for clipboard
    TextEdit {
        id: clipboardHelper
        visible: false
    }

    Menu {
        id: contextMenu
        property string currentPath: ""
        property bool currentIsDir: false

        MenuItem {
            text: "Upload..."
            icon.source: "qrc:/Cosmonix/Assets/icons/actions/import.svg"
            icon.color: Theme.colorSurface.contrast
            onTriggered: uploadFileDialog.open()
        }
        MenuItem {
            text: "Download"
            icon.source: "qrc:/Cosmonix/Assets/icons/actions/download.svg"
            icon.color: Theme.colorSurface.contrast
            onTriggered: {
                downloadFolderDialog.remotePath = contextMenu.currentPath;
                downloadFolderDialog.isDir = contextMenu.currentIsDir;
                downloadFolderDialog.open();
            }
        }
        MenuItem {
            text: "Copy Path"
            icon.source: "qrc:/Cosmonix/Assets/icons/actions/copy.svg"
            icon.color: Theme.colorSurface.contrast
            onTriggered: {
                clipboardHelper.text = contextMenu.currentPath;
                clipboardHelper.selectAll();
                clipboardHelper.copy();
            }
        }
        MenuItem {
            text: "Edit"
            visible: !contextMenu.currentIsDir
            icon.source: "qrc:/Cosmonix/Assets/icons/actions/edit.svg"
            icon.color: Theme.colorSurface.contrast
            onTriggered: {
                sftpModel.client.openInEditor(contextMenu.currentPath);
            }
        }
        MenuSeparator {}
        MenuItem {
            text: "Delete"
            icon.source: "qrc:/Cosmonix/Assets/icons/actions/delete.svg"
            icon.color: Theme.colorError.light
            onTriggered: {
                sftpModel.client.deleteFile(contextMenu.currentPath);
            }
        }
        MenuItem {
            text: "Refresh"
            icon.source: "qrc:/Cosmonix/Assets/icons/actions/refresh.svg"
            icon.color: Theme.colorSurface.contrast
            onTriggered: sftpModel.refresh()
        }
    }

    FileDialog {
        id: uploadFileDialog
        title: "Select File to Upload"
        currentFolder: StandardPaths.standardLocations(StandardPaths.HomeLocation)[0]
        onAccepted: {
            var localPath = selectedFile.toString().replace("file://", "");
            if (Qt.platform.os === "windows" && localPath.startsWith("/"))
                localPath = localPath.substring(1);

            var fileName = localPath.split('/').pop();
            // Upload to current directory
            var remoteTarget = sftpModel.currentPath;
            if (!remoteTarget.endsWith("/"))
                remoteTarget += "/";
            remoteTarget += fileName;

            sftpModel.client.uploadFile(localPath, remoteTarget);
        }
    }

    FolderDialog {
        id: downloadFolderDialog
        property string remotePath: ""
        property bool isDir: false
        onAccepted: {
            var localDir = selectedFolder.toString().replace("file://", "");
            if (Qt.platform.os === "windows" && localDir.startsWith("/"))
                localDir = localDir.substring(1);
            var fileName = remotePath.split('/').pop();
            if (isDir) {
                sftpModel.client.downloadDirectory(remotePath, localDir + "/" + fileName);
            } else {
                sftpModel.client.downloadFile(remotePath, localDir + "/" + fileName);
            }
        }
    }

    Dialog {
        id: overwriteDialog
        property string localPath: ""
        property string remotePath: ""

        title: "Confirm Overwrite"
        anchors.centerIn: parent
        modal: true
        standardButtons: Dialog.Yes | Dialog.No

        Text {
            width: 250
            wrapMode: Text.Wrap
            text: "The file '" + overwriteDialog.remotePath + "' already exists. Overwrite?"
            color: Theme.colorSurface.contrast
        }

        onAccepted: sftpModel.client.confirmUpload(overwriteDialog.localPath, overwriteDialog.remotePath, true)
        onRejected: sftpModel.client.confirmUpload(overwriteDialog.localPath, overwriteDialog.remotePath, false)
    }
}
