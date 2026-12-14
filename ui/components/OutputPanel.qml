import QtQuick
import QtQuick.Layouts
import QtQuick.Dialogs
import "../format.js" as Format

Rectangle {
    id: panel

    objectName: "outputPanel"

    property string toolId: ""
    property string toolNameKey: ""
    property var files: []
    property var extra: ({})
    property string name: ""
    property string directory: ""

    property string statusText: ""
    property string errorText: ""
    property var saved: []

    readonly property int reduction: {
        if (toolId !== "compress" || saved.length === 0 || files.length === 0)
            return 0;
        const original = tool.inspect(files[0]).bytes;
        const result = tool.inspect(saved[0]).bytes;
        if (!original || original <= 0)
            return 0;
        return Math.round((1 - result / original) * 100);
    }

    function prepare(file) {
        if (name === "") {
            name = tool.suggestedName(toolId, file);
            nameField.text = name;
        }
        if (directory === "")
            directory = tool.directoryOf(file);
    }

    function forget(file) {
        name = tool.suggestedName(toolId, file);
        nameField.text = name;
        directory = tool.directoryOf(file);
        saved = [];
        errorText = "";
        statusText = "";
    }

    function complain(key, values) {
        // Without values, tf() would be handed undefined; t() is enough then.
        errorText = values ? i18n.tf(key, values) : i18n.t(key);
        statusText = "";
        saved = [];
    }

    function run() {
        errorText = "";
        statusText = "";
        saved = [];
        const request = {
            "tool": toolId,
            "files": files,
            "directory": directory,
            "name": name
        };
        const keys = Object.keys(extra);
        for (let i = 0; i < keys.length; ++i)
            request[keys[i]] = extra[keys[i]];
        tool.start(request);
    }

    radius: 12
    color: Qt.lighter(theme.colors.background, 1.08)
    border.width: 1
    border.color: Qt.rgba(1, 1, 1, 0.06)

    Connections {
        target: tool

        function onStatus(key, arguments) {
            if (!tool.busy)
                return;
            panel.statusText = i18n.tf(key, arguments);
        }

        function onFailed(key, arguments) {
            panel.errorText = i18n.tf(key, arguments);
            panel.statusText = "";
            panel.saved = [];
        }

        function onCompleted(paths) {
            panel.statusText = "";
            panel.errorText = "";
            panel.saved = paths;
        }

        function onCancelled() {
            panel.statusText = "";
            panel.errorText = "";
            panel.saved = [];
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: i18n.t(panel.toolNameKey)
            color: theme.colors.bright_foreground
            font.pixelSize: 17
            font.weight: Font.DemiBold
        }

        Text {
            text: i18n.t("Name")
            color: theme.colors.muted
            font.pixelSize: 11
        }

        TextEntry {
            id: nameField
            Layout.fillWidth: true
            placeholder: i18n.t("Document name")
            onEdited: panel.name = text
        }

        Text {
            text: i18n.t("Folder")
            color: theme.colors.muted
            font.pixelSize: 11
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: panel.directory
                color: theme.colors.foreground
                font.pixelSize: 11
                elide: Text.ElideMiddle
            }

            SmallButton {
                text: i18n.t("Change…")
                onClicked: folderDialog.open()
            }
        }

        Item { Layout.fillHeight: true }

        ProgressBar {
            Layout.fillWidth: true
            visible: tool.busy
            value: tool.progress
        }

        Text {
            Layout.fillWidth: true
            visible: panel.statusText.length > 0
            text: panel.statusText
            color: theme.colors.muted
            font.pixelSize: 11
            wrapMode: Text.WordWrap
        }

        Text {
            Layout.fillWidth: true
            visible: panel.errorText.length > 0
            text: panel.errorText
            color: theme.colors.red
            font.pixelSize: 11
            wrapMode: Text.WordWrap
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            visible: panel.saved.length > 0

            Text {
                text: i18n.t("Saved files")
                color: theme.colors.muted
                font.pixelSize: 11
            }

            Repeater {
                model: panel.saved

                Text {
                    Layout.fillWidth: true
                    text: "· " + Format.name(modelData)
                    color: theme.colors.foreground
                    font.pixelSize: 11
                    elide: Text.ElideMiddle
                }
            }

            Text {
                visible: panel.saved.length > 0
                text: i18n.tf("Final size: %1",
                              [Format.size(panel.saved.length > 0 ? tool.inspect(panel.saved[0]).bytes : 0)])
                color: theme.colors.muted
                font.pixelSize: 11
            }

            Text {
                visible: panel.toolId === "compress" && panel.saved.length > 0 && panel.reduction > 0
                text: i18n.tf("Reduction: %1%", [panel.reduction])
                color: theme.colors.accent
                font.pixelSize: 11
            }

            Text {
                visible: panel.toolId === "compress" && panel.saved.length > 0 && panel.reduction <= 0
                text: i18n.t("It couldn't be made smaller.")
                color: theme.colors.yellow
                font.pixelSize: 11
            }

            SmallButton {
                text: i18n.t("Open folder")
                onClicked: Qt.openUrlExternally(Format.fileUrl(panel.directory))
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            PrimaryButton {
                Layout.fillWidth: true
                text: i18n.t(panel.toolNameKey)
                enabled: tool.busy || panel.files.length > 0
                onClicked: panel.run()
            }

            SmallButton {
                text: i18n.t("Cancel")
                visible: tool.busy
                onClicked: tool.cancel()
            }
        }
    }

    FolderDialog {
        id: folderDialog
        title: i18n.t("Choose the folder")
        currentFolder: Format.fileUrl(panel.directory.length > 0
                                      ? panel.directory
                                      : tool.directoryOf(""))
        onAccepted: panel.directory = Format.pathFromUrl(selectedFolder)
    }
}
