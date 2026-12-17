import QtQuick

FocusScope {
    id: overlay

    required property bool shown
    required property bool animate
    readonly property bool held: enabled && (hover.hovered || activeFocus)

    enabled: shown
    opacity: shown ? 1 : 0
    visible: opacity > 0

    Behavior on opacity {
        enabled: overlay.animate
        NumberAnimation {
            duration: overlay.shown ? 160 : 320
            easing.type: Easing.OutQuad
        }
    }

    HoverHandler {
        id: hover
    }

    // Absorb clicks on padding between the controls.
    MouseArea {
        anchors.fill: parent
    }
}
