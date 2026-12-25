import QtQuick

// The place a question takes where the filmstrip parts, lit by the open photo.
Item {
    id: strip

    required property string thumbnail
    // Thumbnail places the filmstrip has moved aside on each side, and how many the question needs.
    required property real parted
    required property int spread
    required property int stride
    readonly property int fullWidth: (2 * spread + 1) * stride - 8
    // The words come last, once there is room.
    readonly property real clarity: Math.max(0, 4 * (parted - spread) + 1)

    // Grows out of the open photo's thumbnail, and shrinks back into it.
    width: parted > 1 ? 104 + (fullWidth - 104) * (parted - 1) / (spread - 1) : 60 + 44 * parted
    height: 32
    opacity: Math.min(1, parted)
    Accessible.role: Accessible.Grouping

    PhotoBack {
        anchors.fill: parent
        photo: strip.visible ? strip.thumbnail : ""
        stride: strip.width
        slot: 0
        slots: 1
    }
    // Keeps the white words readable over a snow scene.
    Rectangle {
        anchors.fill: parent
        color: "#40090a0d"
        border.color: "#33ffffff"
    }
}
