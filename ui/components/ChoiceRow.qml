import QtQuick

Row {
    id: row

    property var options: []
    property string current: ""
    signal chosen(string id)

    spacing: 8

    Repeater {
        model: row.options

        delegate: Rectangle {
            required property var modelData

            implicitWidth: text.implicitWidth + 24
            implicitHeight: 32
            radius: 8
            color: row.current === modelData.id
                   ? Qt.rgba(1, 1, 1, 0.12)
                   : hover.containsMouse ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(1, 1, 1, 0.03)
            border.width: 1
            border.color: row.current === modelData.id
                          ? theme.colors.accent
                          : Qt.rgba(1, 1, 1, 0.08)

            Text {
                id: text
                anchors.centerIn: parent
                text: modelData.label
                color: row.current === modelData.id
                       ? theme.colors.bright_foreground
                       : theme.colors.foreground
                font.pixelSize: 12
            }

            MouseArea {
                id: hover
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: row.chosen(modelData.id)
            }
        }
    }
}
