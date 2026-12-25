import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: tile

    required property string thumbnail
    required property string fileName
    required property bool favorite
    required property string pair
    required property int index
    required property bool selected
    property bool small: false
    readonly property bool ready: picture.status === Image.Ready
    // While true, a picture that finishes loading fades in.
    property bool arriving: false
    property real arrived: ready ? 1 : 0
    Behavior on arrived {
        enabled: tile.arriving
        NumberAnimation {
            duration: 180
            easing.type: Easing.OutCubic
        }
    }

    // In the filmstrip, a thumbnail already grows under the pointer, so only the open photo has a frame.
    // Its color comes from the photo.
    readonly property int frame: small ? (selected ? 1 : 0) : selected ? 2 : hovered ? 1 : 0
    horizontalPadding: small ? leftInset + frame : 9
    topPadding: small ? topInset + frame : 9
    bottomPadding: small ? bottomInset + frame : 9
    focusPolicy: Qt.NoFocus
    Accessible.name: fileName + (favorite ? qsTr(", favorite") : "") + (pair ? qsTr(", RAW and %1").arg(pair) : "")
    Accessible.selected: selected
    ToolTip {
        visible: !tile.small && tile.hovered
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
        opacity: tile.ready ? tile.arrived : 1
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
            visible: tile.pair !== ""
            anchors.margins: 4
            anchors.left: parent.left
            anchors.top: parent.top
            text: "R+" + tile.pair.charAt(0)
            color: "white"
            font.pixelSize: 11
            style: Text.Outline
            styleColor: "black"
        }
    }
    background: Rectangle {
        // Holds the place in the filmstrip until the photo is ready, so a fast swipe leaves no gap.
        color: !tile.small ? "#0affffff" : tile.arrived === 1 ? "transparent" : "#1fffffff"
        radius: 2
        border.width: tile.small ? 0 : tile.frame
        border.color: tile.selected ? "white" : "#99ffffff"

        // The camera's own small picture appears at once. The accurate thumbnail covers it when ready.
        Image {
            anchors.fill: parent
            anchors.margins: tile.frame
            source: tile.small && tile.arrived < 1 ? tile.thumbnail.replace("thumbnails/", "thumbnails/quick-") : ""
            asynchronous: true
            fillMode: Image.PreserveAspectCrop
            clip: true
        }
        BorderImage {
            objectName: "photoFrame"
            anchors.fill: parent
            visible: tile.small && tile.selected
            source: visible ? tile.thumbnail.replace("thumbnails/", "thumbnails/frame-") : ""
            asynchronous: true
            smooth: false
            border {
                left: 1
                top: 1
                right: 1
                bottom: 1
            }
        }
    }
    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }
}
