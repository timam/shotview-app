pragma ComponentBehavior: Bound

import QtQuick

// The soft shadow of the drawn window, menu or photo it fills. Plain rectangles, so it also shows without a GPU.
// It ends 34 below, above the filmstrip.
Item {
    id: shadow
    objectName: "lessonShadow"

    property real radius: 0

    anchors.fill: parent
    z: -1

    Repeater {
        model: 12
        Rectangle {
            required property int index
            readonly property real spread: 24 * Math.pow((index + 1) / 12, 1.7)
            x: -spread
            y: 10 - spread
            width: shadow.width + 2 * spread
            height: shadow.height + 2 * spread
            radius: shadow.radius + spread
            color: "#08000000"
        }
    }
}
