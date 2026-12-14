import QtQuick

Rectangle {
    id: chip

    property string text: ""
    property string tone: "quiet"

    implicitHeight: label.implicitHeight + 8
    implicitWidth: label.implicitWidth + 18
    radius: height / 2
    color: tone === "error" ? Qt.rgba(0.97, 0.46, 0.56, 0.14) : Qt.rgba(1, 1, 1, 0.05)
    border.width: tone === "accent" ? 1 : 0
    border.color: theme.colors.accent

    Text {
        id: label
        anchors.centerIn: parent
        text: chip.text
        color: chip.tone === "error" ? theme.colors.red
             : chip.tone === "accent" ? theme.colors.accent
             : theme.colors.muted
        font.pixelSize: 11
    }
}
