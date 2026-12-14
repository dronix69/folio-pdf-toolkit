import QtQuick

Rectangle {
    id: button

    property string text: ""
    signal clicked()

    implicitWidth: label.implicitWidth + 36
    implicitHeight: 38
    radius: 10
    color: !enabled ? Qt.rgba(1, 1, 1, 0.06)
                    : hover.containsMouse ? Qt.lighter(theme.colors.accent, 1.12)
                                          : theme.colors.accent
    opacity: enabled ? 1 : 0.55

    Text {
        id: label
        anchors.centerIn: parent
        text: button.text
        color: theme.colors.accent_foreground
        font.pixelSize: 13
        font.weight: Font.DemiBold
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
