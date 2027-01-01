pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// The photo's camera in white lines. Another camera draws itself while the last one fades.
Item {
    id: root

    // The session's camera: maker, name, bounds and lines.
    property var art
    // False in a rush and with reduced motion: the camera is there at once.
    property bool animate: true
    property bool large: false
    // Empty without a drawing.
    readonly property string camera: art?.lines?.length ? art.maker + " " + art.name : ""
    property string shown

    function show() {
        if (camera === shown)
            return;
        shown = camera;
        draw.stop();
        fade.stop();
        const moves = animate;
        gone.art = moves ? drawn.art : null;
        drawn.art = camera ? art : null;
        drawn.progress = moves && camera ? 0 : 1;
        drawn.opacity = drawn.progress;
        if (gone.art)
            fade.start();
        if (moves && camera)
            draw.start();
    }

    implicitWidth: large ? 360 : 180
    implicitHeight: large ? 270 : 150
    onCameraChanged: show()
    Component.onCompleted: show()
    Accessible.role: Accessible.Graphic
    Accessible.name: camera
    Accessible.ignored: !camera

    component Line: ShapePath {
        property real thickness
        property alias data: outline.path
        strokeColor: "white"
        strokeWidth: thickness * (root.large ? .62 : 1)
        fillColor: "transparent"
        capStyle: ShapePath.RoundCap
        joinStyle: ShapePath.RoundJoin
        PathSvg {
            id: outline
        }
    }

    component Drawing: Shape {
        id: shape

        property var art: null
        property real progress: 1
        readonly property rect box: art?.bounds ?? Qt.rect(0, 0, 1, 1)

        visible: art !== null
        preferredRendererType: Shape.CurveRenderer
        transformOrigin: Item.TopLeft
        scale: Math.min(root.width / box.width, root.height / box.height)
        // At the left edge, as the lines and words below it. The large one stands on the words.
        x: -box.x * scale
        y: (root.height - box.height * scale) / (root.large ? 1 : 2) - box.y * scale

        Line {
            thickness: 2
            data: shape.art?.lines[0] ?? ""
            trim.end: shape.progress
        }
        Line {
            thickness: 1.1
            data: shape.art?.lines[1] ?? ""
            trim.end: shape.progress
        }
        Line {
            thickness: .7
            data: shape.art?.lines[2] ?? ""
            trim.end: shape.progress
        }
    }

    Drawing {
        id: gone
        objectName: "cameraGone"
        visible: art !== null && opacity > 0
    }
    Drawing {
        id: drawn
        objectName: "cameraDrawn"
    }

    ParallelAnimation {
        id: draw
        NumberAnimation {
            target: drawn
            property: "progress"
            to: 1
            duration: 520
            easing.type: Easing.BezierSpline
            easing.bezierCurve: [.3, .1, .2, 1, 1, 1]
        }
        NumberAnimation {
            target: drawn
            property: "opacity"
            to: 1
            duration: 208
        }
    }
    SequentialAnimation {
        id: fade
        PropertyAction {
            target: gone
            property: "opacity"
            value: 1
        }
        PauseAnimation {
            duration: 100
        }
        NumberAnimation {
            target: gone
            property: "opacity"
            to: 0
            duration: 240
            easing.type: Easing.InQuad
        }
    }
}
