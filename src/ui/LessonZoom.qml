import QtQuick

// A double-click makes the photo larger around the pointer.
Lesson {
    id: lesson

    length: 6000
    still: .6
    Accessible.role: Accessible.StaticText
    Accessible.name: qsTr("Double-click a photo to zoom in, and again to see all of it.")

    // What the pointer is on, as parts of the photo.
    readonly property point spot: Qt.point(.42, .74)

    cursor.x: stand.x + along([[0, 690 * unit], [.3, spot.x * stand.width]])
    cursor.y: stand.y + along([[0, 608 * unit], [.3, spot.y * stand.height]])
    cursor.opacity: along([[0, 0], [.04, 1], [.92, 1, true], [.97, 0]])
    // Two clicks.
    cursor.scale: along([[.34, 1], [.355, .8], [.37, 1], [.385, .8], [.4, 1]])

    Item {
        id: frame
        objectName: "lessonPhoto"
        x: lesson.stand.x
        y: lesson.stand.y
        width: lesson.stand.width
        height: lesson.stand.height
        clip: true
        opacity: lesson.along([[.16, 0], [.2, 1], [.92, 1, true], [.97, 0]])
        visible: opacity > 0
        Image {
            id: zoomed
            objectName: "lessonZoomed"
            readonly property real zoom: lesson.along([[.4, 1], [.52, 2.6], [.72, 2.6], [.84, 1]])
            width: frame.width
            height: frame.height
            transform: Scale {
                origin.x: lesson.spot.x * frame.width
                origin.y: lesson.spot.y * frame.height
                xScale: zoomed.zoom
                yScale: zoomed.zoom
            }
            source: "scenes/tour/large-2846.jpg"
            mipmap: true
            asynchronous: true
        }
    }
}
