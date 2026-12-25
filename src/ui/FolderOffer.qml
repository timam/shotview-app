pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// Stands in for the filmstrip while macOS keeps the folder's other photos from ShotView.
AbstractButton {
    id: offer

    required property string photo
    required property int stride
    required property int sides
    required property bool animate
    // From 0 to 1 while the button turns into the open photo's thumbnail.
    property real closing: 0
    // Grows a little under the pointer, into the gaps beside it. The pointer target stays fixed.
    property real lift: closing === 0 && (hovered || visualFocus) ? 4 : 0
    Behavior on lift {
        enabled: offer.animate
        NumberAnimation {
            duration: 300
            easing.type: Easing.OutQuint
        }
    }
    topInset: -lift
    bottomInset: -lift
    leftInset: -lift
    rightInset: -lift

    // Fills the filmstrip's three middle slots, so each print lies exactly where a thumbnail will.
    implicitWidth: 3 * stride - 8
    implicitHeight: 32
    width: implicitWidth + (stride - implicitWidth) * closing
    opacity: 1 - closing
    focusPolicy: Qt.TabFocus
    hoverEnabled: true
    text: qsTr("SEE THE REST")
    Accessible.name: qsTr("See the rest of the photos in this folder")

    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }

    contentItem: Text {
        visible: offer.closing === 0
        text: offer.text
        color: "white"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        font.family: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"
        font.pixelSize: 11
        font.weight: Font.Medium
        font.letterSpacing: 1.5
    }
    background: Item {
        Image {
            anchors.fill: parent
            source: offer.photo
            sourceSize: Qt.size(10, 7)
            asynchronous: true
            fillMode: Image.PreserveAspectCrop
            clip: true
        }
        // Dark enough to keep the white words readable over a snow scene.
        Rectangle {
            anchors.fill: parent
            radius: 2
            color: offer.hovered || offer.visualFocus ? "#8a090a0d" : "#99090a0d"
            border.color: offer.visualFocus ? "#ffc985" : offer.hovered ? "#80ffffff" : "#33ffffff"
            border.width: offer.visualFocus ? 2 : 1
            Behavior on color {
                enabled: offer.animate
                ColorAnimation {
                    duration: 200
                }
            }
        }
    }

    Repeater {
        model: 2 * offer.sides
        PhotoBack {
            required property int index
            readonly property bool after: index % 2 === 1

            readonly property int distance: Math.floor(index / 2)

            photo: offer.photo
            stride: offer.stride
            slot: after ? distance + 2 : -distance - 2
            slots: 2 * offer.sides + 3
            visible: offer.closing === 0
            x: after ? offer.width + 8 + distance * offer.stride : -(distance + 1) * offer.stride
            width: offer.stride - 8
            height: offer.height
        }
    }
}
