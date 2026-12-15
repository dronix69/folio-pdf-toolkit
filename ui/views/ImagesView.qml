import QtQuick
import QtQuick.Layouts
import QtQuick.Dialogs
import "../components"
import "../format.js" as Format

Item {
    id: view

    property string toolId: "images"
    property var initialFiles: []
    signal back()

    property var files: []
    property string pageSize: "a4"
    property string orientation: "auto"
    property string fit: "keep"
    property string margin: "10"

    Component.onCompleted: importInitial()
    onInitialFilesChanged: importInitial()

    function importInitial() {
        if (initialFiles && initialFiles.length > 0)
            addFiles(initialFiles);
    }

    function addFiles(paths) {
        const list = files.slice();
        for (let i = 0; i < paths.length; ++i) {
            const info = tool.inspect(paths[i]);
            if (!info.valid || info.kind !== "picture") {
                output.complain("%1 isn't a JPG, JPEG or PNG picture.", [info.name]);
                continue;
            }
            if (list.indexOf(paths[i]) < 0)
                list.push(paths[i]);
        }
        const wasEmpty = files.length === 0;
        files = list;
        if (files.length > 0) {
            if (wasEmpty)
                output.forget(files[0]);
            else
                output.prepare(files[0]);
        }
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
                text: i18n.t("Images to PDF")
                color: theme.colors.bright_foreground
                font.pixelSize: 22
                font.weight: Font.DemiBold
            }

            Item { Layout.fillWidth: true }

            Text {
                Layout.maximumWidth: view.width * 0.3
                text: i18n.tf("%1 pictures", [view.files.length])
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
                spacing: 10

                FileList {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.min(implicitHeight, 220)
                    files: view.files
                    thumbnails: true
                    subtitleFor: function(path) {
                        const info = tool.inspect(path);
                        return info.width + " × " + info.height + " · " + Format.size(info.bytes);
                    }
                    onRemoveRequested: view.removeAt(index)
                    onUpRequested: view.move(index, -1)
                    onDownRequested: view.move(index, 1)
                    onDropRequested: view.moveTo(path, index)
                }

                RowLayout {
                    spacing: 10

                    SmallButton {
                        text: i18n.t("Add pictures…")
                        onClicked: picker.open()
                    }

                    Text {
                        text: i18n.t("Pages follow this order.")
                        color: theme.colors.muted
                        font.pixelSize: 11
                    }
                }

                Text {
                    text: i18n.t("Page size")
                    color: theme.colors.muted
                    font.pixelSize: 11
                }

                ChoiceRow {
                    options: [
                        { "id": "a4", "label": "A4" },
                        { "id": "letter", "label": i18n.t("Letter") },
                        { "id": "oficio", "label": i18n.t("Oficio") },
                        { "id": "original", "label": i18n.t("Original size") }
                    ]
                    current: view.pageSize
                    onChosen: view.pageSize = id
                }

                Text {
                    text: i18n.t("Orientation")
                    color: theme.colors.muted
                    font.pixelSize: 11
                }

                ChoiceRow {
                    options: [
                        { "id": "auto", "label": i18n.t("Automatic") },
                        { "id": "portrait", "label": i18n.t("Portrait") },
                        { "id": "landscape", "label": i18n.t("Landscape") }
                    ]
                    current: view.orientation
                    onChosen: view.orientation = id
                }

                RowLayout {
                    spacing: 16

                    ColumnLayout {
                        spacing: 6

                        Text {
                            text: i18n.t("Fit")
                            color: theme.colors.muted
                            font.pixelSize: 11
                        }

                        ChoiceRow {
                            options: [
                                { "id": "keep", "label": i18n.t("Keep proportions") },
                                { "id": "stretch", "label": i18n.t("Stretch") }
                            ]
                            current: view.fit
                            onChosen: view.fit = id
                        }
                    }

                    ColumnLayout {
                        spacing: 6

                        Text {
                            text: i18n.t("Margin (mm)")
                            color: theme.colors.muted
                            font.pixelSize: 11
                        }

                        TextEntry {
                            id: marginField
                            implicitWidth: 90
                            text: view.margin
                            placeholder: "10"
                            onEdited: view.margin = text
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: !deps.available("img2pdf")
                    text: i18n.t("img2pdf isn't installed: the built-in writer draws the pages and re-encodes JPEGs.")
                    color: theme.colors.yellow
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }

                Item { Layout.fillHeight: true }
            }

            OutputPanel {
                id: output
                Layout.preferredWidth: Math.min(340, Math.max(250, view.width * 0.38))
                Layout.fillHeight: true
                toolId: view.toolId
                toolNameKey: "Images to PDF"
                files: view.files
                extra: ({
                    "size": view.pageSize,
                    "orientation": view.orientation,
                    "fit": view.fit,
                    "margin": Number(view.margin.length > 0 ? view.margin : "0")
                })
            }
        }
    }

    FileDialog {
        id: picker
        title: i18n.t("Add pictures…")
        fileMode: FileDialog.OpenFiles
        nameFilters: [i18n.t("Pictures (*.jpg *.jpeg *.png)")]
        onAccepted: {
            const paths = [];
            for (let i = 0; i < selectedFiles.length; ++i)
                paths.push(Format.pathFromUrl(selectedFiles[i]));
            view.addFiles(paths);
        }
    }
}
