pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: tile

    required property string thumbnail
    required property string fileName
    required property bool favorite
    required property string pair
    // Which file of a pair is in front. The other looks out from behind: the RAW above, the JPEG or HEIC below.
    required property bool rawFront
    property bool animate: true
    property real turned: rawFront ? 1 : 0
    Behavior on turned {
        enabled: tile.animate
        NumberAnimation {
            duration: 240
            easing.type: Easing.InOutCubic
        }
    }
    required property int index
    required property bool selected
    property bool small: false
    readonly property bool ready: picture.status === Image.Ready

    // In the filmstrip, a thumbnail already grows under the pointer, so only the open photo has a frame.
    // Its color comes from the photo.
    readonly property int frame: small ? (selected ? 1 : 0) : selected ? 2 : hovered ? 1 : 0
    horizontalPadding: small ? leftInset + frame : 9
    topPadding: small ? topInset + frame : 9
    bottomPadding: bottomInset + (small ? frame : 9)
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
        // The other file comes over this one behind a thin line.
        Rectangle {
            visible: tile.pair !== "" && tile.selected && opacity > 0
            y: Math.round(tile.turned * parent.height)
            width: parent.width
            height: 1
            color: "white"
            opacity: .85 * Math.min(1, 5 * tile.turned, 5 * (1 - tile.turned))
        }
    }
    background: Rectangle {
        // Holds the place in the filmstrip until the photo is ready, so a fast swipe leaves no gap.
        color: !tile.small ? "#0affffff" : tile.ready ? "transparent" : "#1fffffff"
        radius: 2
        border.width: tile.small ? 0 : tile.frame
        border.color: tile.selected ? "white" : "#99ffffff"

        PairEdge {
            above: true
        }
        PairEdge {
            above: false
        }

        // The camera's own small picture appears at once. The accurate thumbnail covers it when ready.
        Image {
            anchors.fill: parent
            anchors.margins: tile.frame
            source: tile.small && !tile.ready ? tile.thumbnail.replace("thumbnails/", "thumbnails/quick-") : ""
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
    // A slice of the other file. Both files show the same picture.
    component PairEdge: Item {
        id: edge
        required property bool above
        readonly property int inset: tile.small ? 0 : 9
        readonly property int reach: !tile.small ? 7 : !tile.selected ? 4 : tile.hovered ? 8 : 6
        readonly property int narrower: tile.small ? (tile.selected ? 5 : 4) : 9
        readonly property real shown: reach * (above ? 1 - tile.turned : tile.turned)
        objectName: above ? "pairAbove" : "pairBelow"
        visible: tile.pair !== "" && shown > 0
        x: inset + narrower
        // One pixel lies under the photo in front.
        y: above ? inset - shown : parent.height - inset - 1
        z: -1
        width: parent.width - 2 * x
        height: shown + 1
        clip: true
        Image {
            y: edge.above ? 0 : edge.height - height
            width: parent.width
            height: edge.parent.height - 2 * edge.inset
            source: edge.visible ? tile.thumbnail : ""
            asynchronous: true
            fillMode: Image.PreserveAspectCrop
        }
        Rectangle {
            anchors.fill: parent
            rotation: edge.above ? 0 : 180
            gradient: Gradient {
                GradientStop {
                    position: .4
                    color: "transparent"
                }
                GradientStop {
                    position: 1
                    color: "#78000000"
                }
            }
        }
        // Light on its outer side, so that it stands out on dark photos.
        Rectangle {
            y: edge.above ? 0 : parent.height - 1
            width: parent.width
            height: 1
            color: "#8cffffff"
        }
    }
    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }
}
