import QtQuick

Rectangle {
    id: field

    property alias text: input.text
    property string placeholder: ""
    signal edited(string text)
    signal accepted()

    // A long name is clipped from the right: the start is what tells two
    // names apart, and while typing the cursor scrolls it into view.
    onTextChanged: if (!input.activeFocus) input.cursorPosition = 0

    implicitHeight: 38
    radius: 8
    clip: true
    color: Qt.rgba(1, 1, 1, 0.05)
    border.width: 1
    border.color: input.activeFocus ? theme.colors.accent : Qt.rgba(1, 1, 1, 0.08)

    TextInput {
        id: input
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        verticalAlignment: TextInput.AlignVCenter
        color: theme.colors.foreground
        font.pixelSize: 13
        selectByMouse: true
        selectionColor: theme.colors.selection
        onTextEdited: field.edited(text)
        onAccepted: field.accepted()
    }

    Text {
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: 12
        visible: input.text.length === 0
        text: field.placeholder
        color: theme.colors.muted
        font.pixelSize: 13
    }
}
