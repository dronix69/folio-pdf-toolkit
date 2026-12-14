import QtQuick
import QtQuick.Layouts

Rectangle {
    id: card

    property var tool
    property bool ready: true
    property string missing: ""
    property bool selected: false
    signal activated()

    readonly property bool hovered: hoverArea.containsMouse

    radius: 12
    color: Qt.lighter(theme.colors.background, selected ? 1.3 : hovered ? 1.2 : 1.12)
    border.width: 1
    border.color: selected || activeFocus ? theme.colors.accent : Qt.rgba(1, 1, 1, 0.06)
    activeFocusOnTab: true

    Accessible.role: Accessible.Button
    Accessible.name: i18n.t(card.tool.nameKey)
    Accessible.description: i18n.t(card.tool.shortKey)

    Keys.onReturnPressed: card.activated()
    Keys.onSpacePressed: card.activated()

    MouseArea {
        id: hoverArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: card.activated()
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 16

        Image {
            Layout.alignment: Qt.AlignTop
            sourceSize.width: 40
            sourceSize.height: 40
            source: "image://toolicon/" + card.tool.icon
                    + "?color=" + encodeURIComponent(theme.colors.foreground)
            smooth: true
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 6

            Text {
                Layout.fillWidth: true
                text: i18n.t(card.tool.nameKey)
                color: theme.colors.bright_foreground
                font.pixelSize: 15
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                Layout.fillHeight: true
                text: i18n.t(card.tool.shortKey)
                color: theme.colors.muted
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                verticalAlignment: Text.AlignTop
            }

            Chip {
                text: card.ready ? i18n.t("Ready") : i18n.tf("Needs %1", [card.missing])
                tone: card.ready ? "accent" : "error"
            }
        }
    }
}
