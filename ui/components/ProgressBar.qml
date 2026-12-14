import QtQuick

Rectangle {
    id: bar

    property real value: 0

    implicitHeight: 6
    radius: 3
    color: Qt.rgba(1, 1, 1, 0.08)

    Rectangle {
        width: Math.max(4, bar.width * Math.min(1, Math.max(0, bar.value) / 100))
        height: parent.height
        radius: 3
        color: theme.colors.accent
        Behavior on width {
            NumberAnimation { duration: 120 }
        }
    }
}
