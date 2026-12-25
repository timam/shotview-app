import QtQuick

// The back of a print, for a photo ShotView cannot see yet. Prints further from the middle are darker.
Rectangle {
    id: back

    required property int distance
    readonly property color paper: ["#a39d92", "#88837a", "#6d6962", "#56534e"][Math.max(0, Math.min(3, distance))]

    radius: 2
    border.color: "#24ffffff"
    gradient: Gradient {
        GradientStop {
            position: 0
            color: Qt.lighter(back.paper, 1.2)
        }
        GradientStop {
            position: 1
            color: Qt.darker(back.paper, 1.4)
        }
    }
}
