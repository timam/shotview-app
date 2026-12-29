pragma ComponentBehavior: Bound

import QtQuick

// The soft shadow of the drawn window, menu or photo it fills. Plain rectangles, so it also shows without a GPU.
Item {
    id: shadow

    property real radius: 0
    property real blur: 24
    property real drop: 10

    anchors.fill: parent
    z: -1

    Repeater {
        model: 12
        Rectangle {
            required property int index
            readonly property real spread: shadow.blur * Math.pow((index + 1) / 12, 1.7)
            x: -spread
            y: shadow.drop - spread
            width: shadow.width + 2 * spread
            height: shadow.height + 2 * spread
            radius: shadow.radius + spread
            color: "#08000000"
        }
    }
}
