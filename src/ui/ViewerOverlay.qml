import QtQuick

FocusScope {
    id: overlay

    required property bool shown
    required property bool animate
    property bool fastFade: false
    readonly property bool held: enabled && (press.active || activeFocus)

    enabled: shown
    opacity: shown ? 1 : 0
    visible: opacity > 0

    Behavior on opacity {
        enabled: overlay.animate
        NumberAnimation {
            duration: overlay.fastFade ? 120 : overlay.shown ? 160 : 320
            easing.type: Easing.OutQuad
        }
    }

    // Observe presses before a child button accepts the event.
    Item {
        anchors.fill: parent
        z: 1
        PointHandler {
            id: press
        }
    }

    // Absorb clicks on padding between the controls.
    MouseArea {
        anchors.fill: parent
    }
}
