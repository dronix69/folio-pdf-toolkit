import QtQuick
import QtQuick.Layouts
import QtQuick.Dialogs
import "../components"
import "../format.js" as Format

Item {
    id: view

    property string toolId: "merge"
    property var initialFiles: []
    signal back()

    property var files: []

    Component.onCompleted: {
        if (initialFiles && initialFiles.length > 0)
            addFiles(initialFiles);
    }

    function addFiles(paths) {
        const list = files.slice();
        for (let i = 0; i < paths.length; ++i) {
            const info = tool.inspect(paths[i]);
            if (info.needsPassword) {
                output.complain("This document is protected with a password.");
                continue;
            }
            if (!info.valid || info.kind !== "pdf") {
                output.complain("%1 isn't a valid PDF.", [info.name]);
                continue;
            }
            if (list.indexOf(paths[i]) < 0)
                list.push(paths[i]);
        }
        files = list;
        if (files.length > 0)
            output.prepare(files[0]);
    }

    function removeAt(index) {
        const list = files.slice();
        list.splice(index, 1);
        files = list;
    }

    function move(index, delta) {
        const target = index + delta;
        if (target < 0 || target >= files.length)
            return;
        const list = files.slice();
        const moved = list.splice(index, 1)[0];
        list.splice(target, 0, moved);
        files = list;
    }

    function moveTo(path, target) {
        const source = files.indexOf(path);
        if (source < 0 || source === target)
            return;
        const list = files.slice();
        const moved = list.splice(source, 1)[0];
        list.splice(Math.min(target, list.length), 0, moved);
        files = list;
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 18

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            SmallButton {
                text: "←"
                onClicked: view.back()
            }

            Text {
                text: i18n.t("Merge PDFs")
                color: theme.colors.bright_foreground
                font.pixelSize: 22
                font.weight: Font.DemiBold
            }

            Item { Layout.fillWidth: true }

            Text {
                Layout.maximumWidth: view.width * 0.3
                text: i18n.tf("%1 documents", [view.files.length])
                color: theme.colors.muted
                font.pixelSize: 12
                elide: Text.ElideRight
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 20

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 12

                FileList {
                    Layout.fillWidth: true
                    files: view.files
                    subtitleFor: function(path) {
                        const info = tool.inspect(path);
                        return i18n.tf("Pages: %1", [info.pages]) + " · " + Format.size(info.bytes);
                    }
                    onRemoveRequested: view.removeAt(index)
                    onUpRequested: view.move(index, -1)
                    onDownRequested: view.move(index, 1)
                    onDropRequested: view.moveTo(path, index)
                }

                RowLayout {
                    spacing: 10

                    SmallButton {
                        text: i18n.t("Add documents…")
                        onClicked: picker.open()
                    }

                    Text {
                        text: i18n.t("The documents are merged in this order.")
                        color: theme.colors.muted
                        font.pixelSize: 11
                    }
                }

                Item { Layout.fillHeight: true }
            }

            OutputPanel {
                id: output
                Layout.preferredWidth: Math.min(340, Math.max(250, view.width * 0.38))
                Layout.fillHeight: true
                toolId: view.toolId
                toolNameKey: "Merge PDFs"
                files: view.files
            }
        }
    }

    FileDialog {
        id: picker
        title: i18n.t("Add documents…")
        fileMode: FileDialog.OpenFiles
        nameFilters: [i18n.t("PDF documents (*.pdf)")]
        onAccepted: {
            const paths = [];
            for (let i = 0; i < selectedFiles.length; ++i)
                paths.push(Format.pathFromUrl(selectedFiles[i]));
            view.addFiles(paths);
        }
    }
}
