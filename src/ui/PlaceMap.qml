pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Effects

// The map around the photo's point: white lines and names on nothing, which fade at their own edges.
Item {
    id: root

    // hidden, waiting, ready or failed.
    required property string stage
    // The last map that was drawn, and where it lies around the photo's point.
    required property string picture
    required property rect frame
    // Where it may show, and the photo's point there. Empty for a photo without a map.
    required property rect view
    required property point spot
    required property bool animate
    // False in a rush: the map is there at once.
    required property bool calm
    // From 0 to 1 while the map opens from its point, after it had failed.
    property real opened: 1
    readonly property bool opening: open.running
    readonly property real reach: 9 + 431 * opened
    property string last: "hidden"
    // The map fades where it was, also when the next photo has none.
    property rect room
    property point middle

    function settle() {
        if (view.width > 0) {
            room = view;
            middle = spot;
        }
    }
    function turn() {
        const failed = last === "failed";
        last = stage;
        fade.stop();
        open.stop();
        opened = 1;
        const shows = stage === "ready";
        if (shows && failed && animate) {
            opacity = 1;
            open.start();
        } else if (animate && calm && (shows || opacity > 0)) {
            fade.to = shows ? 1 : 0;
            fade.start();
        } else {
            opacity = shows ? 1 : 0;
        }
    }

    onViewChanged: settle()
    onSpotChanged: settle()
    onStageChanged: turn()
    Component.onCompleted: {
        settle();
        turn();
    }
    x: room.x
    y: room.y
    width: room.width
    height: room.height
    clip: true
    opacity: 0
    visible: opacity > 0

    NumberAnimation on opacity {
        id: fade
        running: false
        duration: 240
    }
    NumberAnimation on opened {
        id: open
        running: false
        from: 0
        to: 1
        duration: 540
        easing.type: Easing.BezierSpline
        easing.bezierCurve: [.4, 0, .2, 1, 1, 1]
    }

    Image {
        id: lines
        objectName: "mapPicture"
        x: root.middle.x + root.frame.x
        y: root.middle.y + root.frame.y
        width: root.frame.width
        height: root.frame.height
        visible: !root.opening
        source: root.picture
        cache: false
    }
    // Only while it opens, because clear corners need the graphics card.
    Loader {
        anchors.fill: lines
        active: root.opening
        sourceComponent: MultiEffect {
            source: lines
            autoPaddingEnabled: false
            maskEnabled: true
            maskThresholdMin: .5
            maskSpreadAtMin: 1
            maskSource: hole
        }
    }
    Item {
        id: hole
        anchors.fill: lines
        visible: false
        layer.enabled: root.opening
        Circle {
            x: -root.frame.x - width / 2
            y: -root.frame.y - width / 2
        }
    }
    Circle {
        x: root.middle.x - width / 2
        y: root.middle.y - width / 2
        visible: root.opening
        opacity: .9 * (1 - root.opened)
        color: "transparent"
        border.color: "white"
    }

    component Circle: Rectangle {
        width: 2 * root.reach
        height: width
        radius: root.reach
    }
}
