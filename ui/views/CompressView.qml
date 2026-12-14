import QtQuick
import QtQuick.Layouts
import QtQuick.Dialogs
import "../components"
import "../format.js" as Format

Item {
    id: view

    property string toolId: "compress"
    property var initialFiles: []
    signal back()

    property var files: []
    property string profile: "recommended"

    Component.onCompleted: importInitial()
    onInitialFilesChanged: importInitial()

    function importInitial() {
        if (initialFiles && initialFiles.length > 0)
            choose(initialFiles[0]);
    }

    function choose(path) {
        const info = tool.inspect(path);
        if (info.needsPassword) {
            output.complain("This document is protected with a password.");
            return;
        }
        if (!info.valid || info.kind !== "pdf") {
            output.complain("%1 isn't a valid PDF.", [info.name]);
            return;
        }
        files = [path];
        output.forget(path);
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
                text: i18n.t("Compress PDF")
                color: theme.colors.bright_foreground
                font.pixelSize: 22
                font.weight: Font.DemiBold
            }

            Item { Layout.fillWidth: true }

            Text {
                visible: view.files.length > 0
                Layout.maximumWidth: view.width * 0.35
                text: i18n.tf("Original size: %1", [Format.size(tool.inspect(view.files[0]).bytes)])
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
                    reorder: false
                    subtitleFor: function(path) {
                        const info = tool.inspect(path);
                        return i18n.tf("Pages: %1", [info.pages]) + " · " + Format.size(info.bytes);
                    }
                    onRemoveRequested: {
                        view.files = [];
                        output.forget("");
                    }
                }

                SmallButton {
                    text: i18n.t("Choose a PDF…")
                    onClicked: picker.open()
                }

                Text {
                    text: i18n.t("Quality")
                    color: theme.colors.muted
                    font.pixelSize: 11
                }

                ChoiceRow {
                    options: [
                        { "id": "light", "label": i18n.t("Light") },
                        { "id": "recommended", "label": i18n.t("Recommended") },
                        { "id": "maximum", "label": i18n.t("Maximum") }
                    ]
                    current: view.profile
                    onChosen: view.profile = id
                }

                Text {
                    Layout.fillWidth: true
                    text: i18n.t("Light keeps the most quality. Recommended balances quality and size. Maximum shrinks the most and softens pictures.")
                    color: theme.colors.muted
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }

                Text {
                    Layout.fillWidth: true
                    text: i18n.t("The original is never replaced.")
                    color: theme.colors.muted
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
                toolNameKey: "Compress PDF"
                files: view.files
                extra: ({ "profile": view.profile })
            }
        }
    }

    FileDialog {
        id: picker
        title: i18n.t("Choose a PDF…")
        fileMode: FileDialog.OpenFile
        nameFilters: [i18n.t("PDF documents (*.pdf)")]
        onAccepted: view.choose(Format.pathFromUrl(selectedFile))
    }
}
