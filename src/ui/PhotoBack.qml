import QtQuick

// The back of a print, for a photo ShotView cannot see yet. The open photo glows through the row,
// out of focus, and each print shows its own part.
Item {
    id: back

    required property string photo
    required property int stride
    // Places from the middle of the row, and how many the row has.
    required property real slot
    required property int slots
    property bool framed: true
    // Laid over the photo, so that it stays behind the words.
    property color shade: "#73090a0d"

    readonly property bool ready: image.status === Image.Ready

    clip: true

    Image {
        id: image
        x: -(back.slot + (back.slots - 1) / 2) * back.stride
        width: back.slots * back.stride
        // Only the photo's middle shows, as on the button. All of it in so low a row would make stripes.
        height: 3.5 * back.height
        y: (back.height - height) / 2
        source: back.photo
        sourceSize: Qt.size(10, 7)
        asynchronous: true
        retainWhileLoading: true
    }
    Rectangle {
        anchors.fill: parent
        color: back.shade
        border.color: "#26ffffff"
        border.width: back.framed ? 1 : 0
    }
}
