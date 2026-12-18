pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: indicator

    required property bool waiting
    required property bool animate
    property real phase: 0

    implicitWidth: 40
    implicitHeight: 24
    visible: waiting && !delay.running
    opacity: visible ? 1 : 0
    Accessible.role: Accessible.ProgressBar
    Accessible.name: qsTr("Loading photo")

    Timer {
        id: delay
        interval: 150
        running: indicator.waiting
    }

    Behavior on opacity {
        enabled: indicator.visible && indicator.animate
        NumberAnimation {
            duration: 100
            easing.type: Easing.OutQuad
        }
    }

    NumberAnimation on phase {
        running: indicator.visible && indicator.animate
        from: 0
        to: 2 * Math.PI
        duration: 1120
        loops: Animation.Infinite
    }

    Repeater {
        model: 2
        delegate: Rectangle {
            required property int index
            readonly property real angle: (indicator.animate ? indicator.phase : 0) + index * Math.PI
            readonly property real depth: Math.sin(angle)

            width: 13
            height: width
            radius: width / 2
            color: index === 0 ? "#ffb74f" : "#4dd3dc"
            x: (indicator.width - width) / 2 - 12 * Math.cos(angle)
            y: (indicator.height - height) / 2 + 2 * depth
            z: 1 + depth
            scale: 1 + .18 * depth
            opacity: .85 + .15 * depth
            antialiasing: true
        }
    }
}
