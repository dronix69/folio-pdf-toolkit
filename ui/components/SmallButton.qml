import QtQuick

Rectangle {
    id: button

    property string text: ""
    signal clicked()

    implicitWidth: Math.max(32, label.implicitWidth + 20)
    implicitHeight: 30
    radius: 8
    color: hover.containsMouse && enabled ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(1, 1, 1, 0.04)
    border.width: 1
    border.color: Qt.rgba(1, 1, 1, 0.08)
    opacity: enabled ? 1 : 0.4

    Text {
        id: label
        anchors.centerIn: parent
        text: button.text
        color: theme.colors.foreground
        font.pixelSize: 12
    }

    MouseArea {
        id: hover
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        enabled: button.enabled
        onClicked: button.clicked()
    }
}
