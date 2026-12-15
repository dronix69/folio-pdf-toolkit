import QtQuick
import QtQuick.Layouts
import "../format.js" as Format

Item {
    id: list

    property var files: []
    property bool reorder: true
    property bool thumbnails: false
    property var subtitleFor: null
    signal removeRequested(int index)
    signal upRequested(int index)
    signal downRequested(int index)
    signal dropRequested(string path, int index)

    implicitHeight: Math.min(view.contentHeight, 280)

    ListView {
        id: view
        width: parent.width
        height: parent.height
        model: list.files
        spacing: 6
        clip: true
        interactive: contentHeight > height

        delegate: Rectangle {
            id: row

            required property int index
            required property string modelData

            width: ListView.view.width
            height: 50
            radius: 8
            color: Qt.rgba(1, 1, 1, 0.04)
            border.width: 1
            border.color: Qt.rgba(1, 1, 1, 0.06)
            opacity: dragArea.dragging ? 0.65 : 1
            z: dragArea.dragging ? 10 : 0

            Drag.active: dragArea.dragging
            Drag.source: row
            Drag.hotSpot.x: width / 2
            Drag.hotSpot.y: height / 2

            DropArea {
                anchors.fill: parent
                enabled: list.reorder

                onDropped: function(drop) {
                    if (drop.source && drop.source !== row)
                        list.dropRequested(drop.source.modelData, row.index)
                }
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 8
                spacing: 10

                Rectangle {
                    visible: list.thumbnails
                    Layout.preferredWidth: 36
                    Layout.preferredHeight: 36
                    radius: 6
                    color: Qt.rgba(1, 1, 1, 0.06)
                    clip: true

                    Image {
                        anchors.fill: parent
                        source: list.thumbnails ? Format.fileUrl(row.modelData) : ""
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                        cache: false
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        Layout.fillWidth: true
                        text: Format.name(row.modelData)
                        color: theme.colors.foreground
                        font.pixelSize: 12
                        elide: Text.ElideMiddle
                    }

                    Text {
                        Layout.fillWidth: true
                        text: list.subtitleFor ? list.subtitleFor(row.modelData) : ""
                        color: theme.colors.muted
                        font.pixelSize: 10
                        elide: Text.ElideRight
                    }
                }

                SmallButton {
                    text: "↑"
                    z: 2
                    visible: list.reorder
                    enabled: list.reorder && row.index > 0
                    onClicked: list.upRequested(row.index)
                }

                SmallButton {
                    text: "↓"
                    z: 2
                    visible: list.reorder
                    enabled: list.reorder && row.index < list.files.length - 1
                    onClicked: list.downRequested(row.index)
                }

                SmallButton {
                    text: "×"
                    z: 2
                    onClicked: list.removeRequested(row.index)
                }
            }

            MouseArea {
                id: dragArea
                property bool dragging: false
                property real pressX: 0
                property real pressY: 0

                anchors.fill: parent
                anchors.rightMargin: 170
                enabled: list.reorder
                cursorShape: Qt.OpenHandCursor
                onPressed: {
                    pressX = mouse.x
                    pressY = mouse.y
                    cursorShape = Qt.ClosedHandCursor
                }
                onPositionChanged: {
                    if (pressed && !dragging
                            && (Math.abs(mouse.x - pressX) > 8
                                || Math.abs(mouse.y - pressY) > 8))
                        dragging = true
                }
                onReleased: {
                    dragging = false
                    cursorShape = Qt.OpenHandCursor
                }
                onCanceled: {
                    dragging = false
                    cursorShape = Qt.OpenHandCursor
                }
            }
        }
    }

    Text {
        visible: list.files.length === 0
        anchors.centerIn: parent
        text: i18n.t("No files chosen yet.")
        color: theme.colors.muted
        font.pixelSize: 12
    }
}
