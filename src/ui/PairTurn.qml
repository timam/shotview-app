import QtQuick

// The open photo while the other file of its stack comes to the front. The picture stays where it is;
// a thin line passes over it, down for the RAW and up for the JPEG, and behind it the other file shows.
// Until that file is ready, the line waits at the edge.
Item {
    id: turn

    required property bool animate
    // True after ↑ and before the RAW is ready, or the other way round.
    readonly property bool held: active && !pass.running
    readonly property bool waiting: held && !patience.running
    property bool down: true
    property int angle: 0
    // From 0 to 1 while the line passes.
    property real passed: 0
    property bool active: false
    readonly property bool upright: angle % 180 === 0

    // True when the photo it holds is the one that comes back.
    property bool returning: false

    // Keeps the photo on screen, just before it goes.
    function hold(picture: url, size: size, turned: int, towardsRaw: bool) {
        if (held) {
            returning = !returning;
            return;
        }
        // Halfway through the other way, the line goes back from where it is.
        const from = pass.running ? 1 - passed : 0;
        pass.stop();
        passed = from;
        returning = false;
        down = towardsRaw;
        angle = turned;
        old.width = size.width;
        old.height = size.height;
        old.source = picture;
        active = true;
        patience.restart();
    }
    // The other photo is ready.
    function go() {
        if (returning)
            return end();
        patience.stop();
        pass.from = passed;
        pass.restart();
    }
    function end() {
        patience.stop();
        pass.stop();
        active = false;
        old.source = "";
    }

    width: upright ? old.width : old.height
    height: upright ? old.height : old.width
    visible: active
    Accessible.ignored: true

    Timer {
        id: patience
        interval: 150
    }
    NumberAnimation {
        id: pass
        target: turn
        property: "passed"
        to: 1
        duration: turn.animate ? 240 : 120
        easing.type: Easing.InOutCubic
        onFinished: turn.end()
    }

    Item {
        readonly property real from: turn.animate && turn.down ? Math.round(turn.passed * turn.height) : 0
        y: from
        width: parent.width
        height: turn.animate ? Math.round((turn.down ? 1 : 1 - turn.passed) * turn.height) - from : turn.height
        opacity: turn.animate ? 1 : 1 - turn.passed
        clip: true
        Image {
            id: old
            x: (turn.width - width) / 2
            y: (turn.height - height) / 2 - parent.y
            rotation: turn.angle
        }
    }
    Rectangle {
        id: edge
        objectName: "pairLine"
        y: Math.min(turn.height - 1, Math.round((turn.down ? turn.passed : 1 - turn.passed) * turn.height))
        width: parent.width
        height: 1
        color: "white"
        opacity: pass.running ? (turn.animate ? .85 * Math.min(1, 5 * turn.passed, 5 * (1 - turn.passed)) : 0) : turn.waiting ? (turn.animate ? beat : .85) : 0
        property real beat: 0
        SequentialAnimation on beat {
            running: turn.waiting && turn.animate
            loops: Animation.Infinite
            NumberAnimation {
                from: 0
                to: 1
                duration: 600
                easing.type: Easing.InOutSine
            }
            NumberAnimation {
                to: 0
                duration: 600
                easing.type: Easing.InOutSine
            }
        }
        Rectangle {
            y: 1
            width: parent.width
            height: Math.min(12, turn.height - edge.y - 1)
            visible: pass.running
            gradient: Gradient {
                GradientStop {
                    position: 0
                    color: "#66000000"
                }
                GradientStop {
                    position: 1
                    color: "transparent"
                }
            }
        }
    }
}
