pragma ComponentBehavior: Bound

import QtQuick

// The arrow keys go from photo to photo.
Lesson {
    id: lesson

    length: 6000
    still: .45
    Accessible.role: Accessible.StaticText
    Accessible.name: qsTr("Press the right or left arrow key to see the next or previous photo.")
    cursor.opacity: 0 // Only keys here.

    Repeater {
        model: [
            {
                photo: 2842,
                stops: [[.2, 0], [.24, 1], [.48, 1], [.5, 0]]
            },
            {
                photo: 2846,
                stops: [[.43, 0], [.47, 1], [.68, 1], [.7, 0]]
            },
            {
                photo: 2850,
                stops: [[.63, 0], [.67, 1], [.94, 1, true], [1, 0]]
            }
        ]
        Image {
            required property var modelData
            objectName: "lessonPassing"
            x: lesson.stand.x
            y: lesson.stand.y
            width: lesson.stand.width
            height: lesson.stand.height
            opacity: lesson.along(modelData.stops)
            visible: opacity > 0
            source: "scenes/tour/large-" + modelData.photo + ".jpg"
            sourceSize.width: Math.min(1600, Math.ceil(Screen.width * Screen.devicePixelRatio))
            mipmap: true
            asynchronous: true
        }
    }

    component Key: Rectangle {
        property real lit: 0
        property alias glyph: arrow.source
        width: 68
        height: 68
        color: "#800c121e"
        border.color: "#99ffffff"
        Rectangle {
            anchors.fill: parent
            color: "white"
            opacity: .55 * parent.lit
        }
        Image {
            id: arrow
            anchors.centerIn: parent
            sourceSize: Qt.size(24, 24)
        }
    }

    Item {
        objectName: "lessonKeys"
        width: 148
        height: 68
        scale: lesson.fit(.6, 110)
        transformOrigin: Item.TopLeft
        x: lesson.stand.x + (lesson.stand.width - width * scale) / 2
        y: lesson.stand.bottom - 34 * lesson.unit - height * scale
        opacity: lesson.along([[0, 0], [.04, 1], [.94, 1, true], [1, 0]])
        visible: opacity > 0
        Key {
            objectName: "lessonLeftKey"
            glyph: "icons/left.svg"
        }
        Key {
            objectName: "lessonRightKey"
            x: 80
            glyph: "icons/right.svg"
            lit: lesson.along([[.18, 0], [.2, 1], [.24, 1], [.28, 0], [.41, 0], [.43, 1], [.47, 1], [.51, 0], [.61, 0], [.63, 1], [.67, 1], [.71, 0]])
        }
    }
}
