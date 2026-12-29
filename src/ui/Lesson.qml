import QtQuick

// One lesson of the tour: a picture that a single clock moves. It takes no clicks and no keyboard.
Item {
    id: lesson
    objectName: "lesson"

    // Without it, the lesson stands still at one moment.
    required property bool animate
    // Holds the clock while the lesson isn't seen.
    property bool paused: false
    // The landscape's place, and the window without the Dock and the menu bar.
    required property rect stand
    required property rect room
    property int length: 7000
    property real still: 0
    // From 0 to 1, again and again.
    property real time: still
    // Sizes are drawn for a landscape 1020 wide.
    readonly property real unit: stand.width / 1020
    // Its x and y are the pointer's tip.
    property alias cursor: cursor

    // The scale of a drawing this high. Beside a small landscape it shrinks no further than least, as far as it fits
    // below the words.
    function fit(least: real, height: real): real {
        return Math.max(unit, Math.min(least, .51 * stand.height / height));
    }

    onAnimateChanged: {
        if (!animate)
            time = still;
    }

    // The value at this time from stops of [time, value]. A stop with true as its third member leaves slowly.
    function along(stops: var): real {
        const next = stops.findIndex(stop => stop[0] > time);
        if (next < 1)
            return stops[next ? stops.length - 1 : 0][1];
        const [start, from, slowly] = stops[next - 1];
        const [end, to] = stops[next];
        const left = (end - time) / (end - start);
        if (!slowly)
            return to + (from - to) * Math.pow(left, 5);
        const gone = 1 - Math.pow(left, 1.6);
        return from + (to - from) * gone * gone * (3 - 2 * gone);
    }

    NumberAnimation {
        target: lesson
        property: "time"
        from: 0
        to: 1
        duration: lesson.length
        loops: Animation.Infinite
        running: lesson.animate
        paused: lesson.animate && lesson.paused
    }

    // Letters of a drawn Mac window. A screen reader hears the lesson's one sentence instead.
    component Label: Text {
        color: "white"
        font.family: ".AppleSystemUIFont"
        Accessible.ignored: true
    }

    Item {
        id: cursor
        objectName: "lessonPointer"
        z: 1
        visible: opacity > 0
        Image {
            x: -.075 * width
            y: -.05 * height
            width: 36
            height: 36
            source: "icons/pointer.svg"
            sourceSize: Qt.size(36, 36)
        }
    }
}
