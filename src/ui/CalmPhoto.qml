import QtQuick

// The photo with its brightest parts eased down, so that white words stand out on it.
Image {
    id: calm

    required property string picture
    // How far the photo is turned, and where all of it is on the parent.
    required property int turn
    required property rect whole
    required property bool animate

    readonly property bool turned: turn % 180 !== 0
    readonly property real longest: Math.max(width, height) * Screen.devicePixelRatio

    x: whole.x + (whole.width - width) / 2
    y: whole.y + (whole.height - height) / 2
    width: turned ? whole.height : whole.width
    height: turned ? whole.width : whole.height
    rotation: turn
    source: picture ? "image://thumbnails/calm/" + encodeURIComponent(Qt.resolvedUrl(picture)) : ""
    sourceSize: {
        const scale = Screen.devicePixelRatio * Math.min(1, 2560 / Math.max(1, longest));
        return Qt.size(Math.round(width * scale), Math.round(height * scale));
    }
    fillMode: Image.PreserveAspectCrop
    asynchronous: true
    retainWhileLoading: true
    opacity: status === Image.Ready ? 1 : 0
    Behavior on opacity {
        enabled: calm.animate
        NumberAnimation {
            duration: 180
        }
    }
}
