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
    property string selectedPath: ""

    SftpTransferModel {
        id: transferModel
        client: root.isActive ? root.session.sftpClient : null
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        visible: root.isActive

        //--- Toolbar ---//
        RowLayout {
            spacing: 4

            Layout.fillWidth: true
            Layout.preferredHeight: 32

            ToolbarButton {
                iconSource: "qrc:/Cosmonix/Assets/icons/actions/back.svg"
                tooltipText: "Up"
                enabled: sftpModel.currentPath !== "/"
                onClicked: sftpModel.navigateUp()
            }

            ToolbarButton {
                iconSource: "qrc:/Cosmonix/Assets/icons/actions/refresh.svg"
                tooltipText: "Refresh"
                onClicked: sftpModel.refresh()
            }

            Item {
                Layout.fillWidth: true
            }
        }

        //--- Current Path ---//
        Rectangle {
            color: Theme.colorSurface.dark
            radius: 4

            Layout.fillWidth: true
            Layout.preferredHeight: 28
            Layout.leftMargin: 8
            Layout.rightMargin: 8

            Text {
                text: sftpModel.currentPath || "/"
                color: Theme.colorSurface.contrast
                font.family: Theme.primaryFont
                font.pixelSize: 11
                elide: Text.ElideMiddle
                opacity: 0.8
                verticalAlignment: Text.AlignVCenter

                anchors {
                    fill: parent
                    leftMargin: 8
                    rightMargin: 8
                }
            }
        }

        //--- File List ---//
        ListView {
            id: listView
            clip: true

            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 4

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
                    id: delegateBackground
                    anchors.fill: parent
                    opacity: dragArea.containsDrag ? 0.3 : 1.0
                    radius: 4

                    color: {
                        if (dragArea.containsDrag) {
                            return Theme.colorPrimary.light;
                        }

                        if (root.selectedPath === delegateRoot.model.path) {
                            return Theme.colorSurface.border;
                        }

                        if (itemMouseArea.containsMouse) {
                            return Theme.colorSurface.light;
                        }

                        return "transparent";
                    }

                    Behavior on color {
                        ColorAnimation { duration: 100 }
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 8
                    spacing: 8

                    anchors {
                        fill: parent
                        leftMargin: 12
                        rightMargin: 8
                    }

                    // Icon
                    CoreIcon {
                        source: delegateRoot.model.isDir ? "qrc:/Cosmonix/Assets/icons/navigation/folder-network.svg" : "qrc:/Cosmonix/Assets/icons/protocol/sftp.svg"
                        color: delegateRoot.model.isDir ? Theme.colorPrimary.light : Theme.colorSurface.contrast

                        Layout.preferredWidth: 16
                        Layout.preferredHeight: 16
                    }

                    // Name
                    Text {
                        text: delegateRoot.model.name
                        color: Theme.colorSurface.contrast
                        font.family: Theme.primaryFont
                        font.pixelSize: 12
                        elide: Text.ElideRight

                        Layout.fillWidth: true
                    }

                    // Size (for files only)
                    Text {
                        text: formatSize(delegateRoot.model.size)
                        color: Theme.colorSurface.contrast
                        font.family: Theme.primaryFont
                        font.pixelSize: 10
                        opacity: 0.6
                        visible: !delegateRoot.model.isDir && delegateRoot.model.name !== ".."

                        function formatSize(bytes) {
                            if (bytes < 1024) {
                                return bytes + " B";
                            }
                            if (bytes < 1024 * 1024) {
                                return (bytes / 1024).toFixed(1) + " KB";
                            }
                            if (bytes < 1024 * 1024 * 1024) {
                                return (bytes / (1024 * 1024)).toFixed(1) + " MB";
                            }

                            return (bytes / (1024 * 1024 * 1024)).toFixed(1) + " GB";
                        }
                    }
                }

                MouseArea {
                    id: itemMouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton

                    onClicked: mouse => {
                        root.selectedPath = delegateRoot.model.path;
                        if (mouse.button === Qt.RightButton && delegateRoot.model.name !== "..") {
                            contextMenu.currentPath = delegateRoot.model.path;
                            contextMenu.currentIsDir = delegateRoot.model.isDir;
                            contextMenu.popup();
                        }
                    }

                    onDoubleClicked: {
                        if (delegateRoot.model.name === "..") {
                            sftpModel.navigateUp();
                        }
                        else if (delegateRoot.model.isDir) {
                            sftpModel.navigateTo(delegateRoot.model.path);
                        }
                        else {
                            sftpModel.client.openInEditor(delegateRoot.model.path);
                        }
                    }
                }

                DropArea {
                    id: dragArea
                    anchors.fill: parent
                    enabled: delegateRoot.model.isDir && delegateRoot.model.name !== ".."

                    onDropped: drop => {
                        if (drop.hasUrls) {
                            for (var i = 0; i < drop.urls.length; i++) {
                                var localPath = drop.urls[i].toString().replace("file://", "");
                                if (Qt.platform.os === "windows" && localPath.startsWith("/")) {
                                    localPath = localPath.substring(1);
                                }

                                var fileName = localPath.split('/').pop();
                                var remoteTarget = delegateRoot.model.path + "/" + fileName;
                                sftpModel.client.uploadFile(localPath, remoteTarget);
                            }
                        }
                    }
                }
            }

            // ScrollBar
            ScrollBar.vertical: ScrollBar {
                id: scrollBar
                policy: ScrollBar.AsNeeded
                active: listView.moving || listView.flicking || mouseOverScrollBar.containsMouse
            }

            MouseArea {
                id: mouseOverScrollBar
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 12
                hoverEnabled: true
            }

            // Drop Area for empty space
            DropArea {
                anchors.fill: parent
                z: -1

                onDropped: drop => {
                    if (drop.hasUrls) {
                        for (var i = 0; i < drop.urls.length; i++) {
                            var localPath = drop.urls[i].toString().replace("file://", "");
                            if (Qt.platform.os === "windows" && localPath.startsWith("/")) {
                                localPath = localPath.substring(1);
                            }

                            var fileName = localPath.split('/').pop();
                            var remoteTarget = sftpModel.currentPath;

                            if (!remoteTarget.endsWith("/")) {
                                remoteTarget += "/";
                            }

                            remoteTarget += fileName;
                            sftpModel.client.uploadFile(localPath, remoteTarget);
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

        //--- Transfer Drawer ---//
        Rectangle {
            id: transferDrawer
            color: Theme.colorBackground.dark
            visible: transferModel.rowCount() > 0
            clip: true

            property bool expanded: false

            Layout.fillWidth: true
            Layout.preferredHeight: expanded ? 200 : (transferModel.rowCount() > 0 ? 40 : 0)

            Behavior on Layout.preferredHeight {
                NumberAnimation {
                    duration: 200
                    easing.type: Easing.InOutQuad
                }
            }

            // Top Header/Summary
            Rectangle {
                id: drawerHeader
                width: parent.width
                height: 40
                color: Theme.colorSurface.dark

                RowLayout {

                    anchors {
                        fill: parent
                        leftMargin: 12
                        rightMargin: 8
                    }

                    Text {
                        text: "Transfers (" + transferModel.rowCount() + ")"
                        color: Theme.colorSurface.contrast
                        font.pixelSize: 11
                        font.bold: true
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    ToolbarButton {
                        iconSource: transferDrawer.expanded ? "qrc:/Cosmonix/Assets/icons/actions/arrow-down.svg" : "qrc:/Cosmonix/Assets/icons/actions/arrow-up.svg"

                        Layout.preferredWidth: 24
                        Layout.preferredHeight: 24

                        onClicked: transferDrawer.expanded = !transferDrawer.expanded
                    }

                    ToolbarButton {
                        iconSource: "qrc:/Cosmonix/Assets/icons/actions/close.svg"
                        visible: !hasActiveTransfers()

                        Layout.preferredWidth: 24
                        Layout.preferredHeight: 24

                        onClicked: {
                            transferModel.clearFinished();
                            transferDrawer.expanded = false;
                        }

                        function hasActiveTransfers() {
                            for (var i = 0; i < transferModel.rowCount(); i++) {
                                var status = transferModel.data(transferModel.index(i, 0), transferModel.StatusRole);
                                if (status === "transferring" || status === "queuing") {
                                    return true;
                                }
                            }

                            return false;
                        }
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: transferDrawer.expanded = !transferDrawer.expanded
                }
            }

            // Detailed List
            ListView {
                model: transferModel
                clip: true

                anchors {
                    top: drawerHeader.bottom
                    bottom: parent.bottom
                    left: parent.left
                    right: parent.right
                }

                delegate: Item {
                    id: delegateRootTransfer
                    width: parent.width
                    height: 50
                    required property var model

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 2

                        RowLayout {
                            Layout.fillWidth: true

                            Text {
                                text: delegateRootTransfer.model.fileName
                                color: Theme.colorSurface.contrast
                                font.pixelSize: 11
                                Layout.fillWidth: true
                                elide: Text.ElideMiddle
                            }

                            CoreIcon {
                                source: "qrc:/Cosmonix/Assets/icons/actions/check.svg"
                                visible: delegateRootTransfer.model.status === "completed"
                                width: 14
                                height: 14
                                color: Theme.colorSuccess.light
                            }

                            CoreIcon {
                                source: "qrc:/Cosmonix/Assets/icons/actions/close.svg"
                                visible: delegateRootTransfer.model.status === "error"
                                width: 14
                                height: 14
                                color: Theme.colorError.light
                            }
                        }

                        ProgressBar {
                            value: delegateRootTransfer.model.totalSize > 0 ? delegateRootTransfer.model.progress / delegateRootTransfer.model.totalSize : 0
                            visible: delegateRootTransfer.model.status === "transferring" || delegateRootTransfer.model.status === "queuing"

                            Material.accent: Theme.colorPrimary.light

                            Layout.fillWidth: true
                            Layout.preferredHeight: 4
                        }

                        Text {
                            text: delegateRootTransfer.model.status === "error" ? delegateRootTransfer.model.error : (delegateRootTransfer.model.status === "completed" ? "Done" : (delegateRootTransfer.model.isUpload ? "Uploading..." : "Downloading..."))
                            color: delegateRootTransfer.model.status === "error" ? Theme.colorError.light : Theme.colorSurface.contrast
                            font.pixelSize: 9
                            opacity: 0.7
                        }
                    }
                }

                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }
            }
        }
    }

    Item {
        anchors.fill: parent
        visible: !root.isActive

        Text {
            anchors.centerIn: parent
            text: "Requires active SSH session"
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

    ///////////////////////
    //--- Connections ---//
    ///////////////////////

    Connections {
        target: root.isActive ? root.session.sftpClient : null

        function onRequestOverwrite(localPath, remotePath) {
            overwriteDialog.localPath = localPath;
            overwriteDialog.remotePath = remotePath;
            overwriteDialog.open();
        }

        function onOperationFinished(description, success, error) {
            if (success && (description.indexOf("Uploading") !== -1 || description.indexOf("Deleting") !== -1 || description.indexOf("Creating") !== -1)) {
                sftpModel.refresh();
            }
        }
    }
}
