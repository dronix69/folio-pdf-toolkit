import QtQuick
import QtQuick.Layouts
import QtQuick.Dialogs
import "../components"
import "../format.js" as Format

Item {
    id: view

    property string toolId: "extract"
    property var initialFiles: []
    signal back()

    property var files: []

    Component.onCompleted: importInitial()
    onInitialFilesChanged: importInitial()

    function importInitial() {
        if (initialFiles && initialFiles.length > 0)
            choose(initialFiles[0]);
    }

    function addPage(number) {
        const current = pages.text.trim();
        pages.text = current.length === 0 ? String(number) : current + ", " + number;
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
        pages.text = "";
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
                text: i18n.t("Extract Pages")
                color: theme.colors.bright_foreground
                font.pixelSize: 22
                font.weight: Font.DemiBold
            }

            Item { Layout.fillWidth: true }

            Text {
                visible: view.files.length > 0
                Layout.maximumWidth: view.width * 0.3
                text: i18n.tf("Pages: %1", [tool.inspect(view.files[0]).pages])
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
                    text: i18n.t("Pages")
                    color: theme.colors.muted
                    font.pixelSize: 11
                }

                TextEntry {
                    id: pages
                    Layout.fillWidth: true
                    placeholder: "1-5, 8"
                }

                SmallButton {
                    visible: view.files.length > 0
                    text: i18n.t("All pages")
                    onClicked: pages.text = "1-" + tool.inspect(view.files[0]).pages
                }

                Text {
                    Layout.fillWidth: true
                    text: i18n.t("Write the pages in the order you want them, like 3, 1-2 or 1-3, 10-15.")
                    color: theme.colors.muted
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }

                Text {
                    visible: view.files.length > 0
                    text: i18n.t("Preview")
                    color: theme.colors.muted
                    font.pixelSize: 11
                }

                Rectangle {
                    visible: view.files.length > 0
                    Layout.fillWidth: true
                    Layout.preferredHeight: 124
                    radius: 8
                    color: Qt.rgba(1, 1, 1, 0.03)
                    border.width: 1
                    border.color: Qt.rgba(1, 1, 1, 0.06)

                    Flickable {
                        objectName: "pagePreview"
                        anchors.fill: parent
                        anchors.margins: 8
                        contentWidth: pageRow.width
                        contentHeight: height
                        clip: true

                        Row {
                            id: pageRow
                            spacing: 8

                            Repeater {
                                model: view.files.length > 0
                                       ? Math.min(tool.inspect(view.files[0]).pages, 60)
                                       : 0

                                delegate: Item {
                                    required property int index

                                    width: 82
                                    height: 108

                                    Rectangle {
                                        id: paper
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.top: parent.top
                                        height: 88
                                        radius: 6
                                        color: Qt.rgba(1, 1, 1, 0.05)
                                        border.width: 1
                                        border.color: Qt.rgba(1, 1, 1, 0.08)
                                        clip: true

                                        Image {
                                            anchors.fill: parent
                                            anchors.margins: 4
                                            source: Format.pdfPageUrl(view.files[0], index, 74)
                                            fillMode: Image.PreserveAspectFit
                                            asynchronous: true
                                            cache: false
                                        }

                                    }

                                    Text {
                                        anchors.top: paper.bottom
                                        anchors.topMargin: 4
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: index + 1
                                        color: theme.colors.muted
                                        font.pixelSize: 10
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: view.addPage(index + 1)
                                    }
                                }
                            }
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: view.files.length > 0
                    text: view.files.length > 0 && tool.inspect(view.files[0]).pages > 60
                          ? i18n.t("Showing the first 60 pages.")
                          : i18n.t("Click a page to add it.")
                    color: theme.colors.muted
                    font.pixelSize: 11
                }

                Item { Layout.fillHeight: true }
            }

            OutputPanel {
                id: output
                Layout.preferredWidth: Math.min(340, Math.max(250, view.width * 0.38))
                Layout.fillHeight: true
                toolId: view.toolId
                toolNameKey: "Extract Pages"
                files: view.files
                extra: ({ "pages": pages.text })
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
