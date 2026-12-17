import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: tile

    required property string thumbnail
    required property string fileName
    required property bool favorite
    required property bool paired
    required property int index
    required property bool selected
    property bool small: false

    padding: small ? 3 : 9
    opacity: !small || hovered || selected ? 1 : .68
    focusPolicy: Qt.NoFocus
    Accessible.name: fileName + (favorite ? qsTr(", favorite") : "") + (paired ? qsTr(", RAW and JPEG") : "")
    Accessible.selected: selected
    ToolTip {
        visible: tile.hovered
        delay: 600
        contentItem: Text {
            text: tile.fileName
            textFormat: Text.PlainText
            color: palette.toolTipText
        }
    }
    contentItem: Image {
        id: picture
        source: tile.thumbnail
        asynchronous: true
        fillMode: Image.PreserveAspectCrop
        clip: true

        Image {
            anchors.centerIn: parent
            visible: picture.status === Image.Error
            source: "icons/image.svg"
            sourceSize: Qt.size(22, 22)
        }

        Image {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 5
            source: "icons/liked.svg"
            visible: tile.favorite
            sourceSize: tile.small ? Qt.size(14, 14) : Qt.size(20, 20)
        }
        Text {
            visible: tile.paired
            anchors.margins: 4
            anchors.left: parent.left
            anchors.top: parent.top
            text: "R+J"
            color: "white"
            font.pixelSize: 11
            style: Text.Outline
            styleColor: "black"
        }
    }
    background: Rectangle {
        color: "#0affffff"
        radius: 5
        border.width: tile.selected ? 2 : tile.hovered ? 1 : 0
        border.color: "#ffffff"
    }
    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }
}
