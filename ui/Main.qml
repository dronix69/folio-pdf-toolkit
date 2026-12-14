import QtQuick
import QtQuick.Layouts
import "components"

Window {
    id: window
    visible: true
    width: 1024
    height: 700
    minimumWidth: 700
    minimumHeight: 520
    title: "Folio PDF Toolkit"
    color: theme.colors.background

    property string activeTool: ""
    property var received: initialFiles

    function viewFor(tool) {
        if (tool === "merge")
            return "views/MergeView.qml";
        if (tool === "split")
            return "views/SplitView.qml";
        if (tool === "compress")
            return "views/CompressView.qml";
        if (tool === "extract")
            return "views/ExtractView.qml";
        if (tool === "images")
            return "views/ImagesView.qml";
        return "";
    }

    function openTool(tool, files) {
        if (viewFor(tool) === "")
            return;
        window.activeTool = tool;
        toolView.setSource(window.viewFor(tool), { "initialFiles": files ? files : [] });
    }

    function dependency(id) {
        const entries = deps.entries;
        for (let i = 0; i < entries.length; ++i)
            if (entries[i].id === id)
                return entries[i];
        return null;
    }

    function ready(tool) {
        if (!tool || !tool.needs)
            return true;
        for (let i = 0; i < tool.needs.length; ++i) {
            const entry = dependency(tool.needs[i]);
            if (!entry || !entry.available)
                return false;
        }
        return true;
    }

    function missing(tool) {
        if (!tool || !tool.needs)
            return "";
        for (let i = 0; i < tool.needs.length; ++i) {
            const entry = dependency(tool.needs[i]);
            if (!entry || !entry.available)
                return entry ? entry.name : tool.needs[i];
        }
        return "";
    }

    Component.onCompleted: {
        if (initialTool !== "")
            openTool(initialTool, initialFiles);
    }

    Shortcut {
        sequences: ["Ctrl+Q", "Ctrl+W"]
        onActivated: Qt.quit()
    }

    Item {
        id: home
        anchors.fill: parent
        visible: window.activeTool === ""

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 20

            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                ColumnLayout {
                    spacing: 4

                    Text {
                        text: "Folio PDF Toolkit"
                        color: theme.colors.bright_foreground
                        font.pixelSize: 24
                        font.weight: Font.DemiBold
                    }

                    Text {
                        text: i18n.t("Advanced PDF tools for Folio, running entirely on this machine.")
                        color: theme.colors.muted
                        font.pixelSize: 13
                    }
                }

                Item { Layout.fillWidth: true }

                RowLayout {
                    spacing: 8

                    Repeater {
                        model: deps.entries

                        Chip {
                            text: modelData.available
                                  ? modelData.name + (modelData.version.length > 0 ? " " + modelData.version : "")
                                  : modelData.name + " · " + i18n.t("Missing")
                            tone: modelData.available ? "quiet" : "error"
                        }
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                columns: 2
                columnSpacing: 16
                rowSpacing: 16

                Repeater {
                    model: tools

                    ToolCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 150
                        tool: modelData
                        ready: window.ready(modelData)
                        missing: window.missing(modelData)
                        onActivated: window.openTool(modelData.id, [])
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                Repeater {
                    model: deps.entries

                    Text {
                        visible: !modelData.available
                        text: modelData.name + " · " + i18n.tf("Install with %1", [modelData.install])
                        color: theme.colors.red
                        font.pixelSize: 11
                    }
                }

                Item { Layout.fillWidth: true }

                Text {
                    text: i18n.t("Nothing leaves this computer.")
                    color: theme.colors.muted
                    font.pixelSize: 11
                }
            }
        }
    }

    Loader {
        id: toolView
        anchors.fill: parent

        onLoaded: {
            if (item)
                item.back.connect(function() {
                    window.activeTool = "";
                    toolView.setSource("");
                });
        }
    }
}
