pragma ComponentBehavior: Bound

import QtQuick

// The start screen's filmstrip, parted around the tour. Its photos move one place with each lesson.
ViewerOverlay {
    id: strip

    // Lights the bar.
    required property string photo
    // From 1 to lessons, or 0 at the start.
    required property int lesson
    required property int lessons
    // The width there is for the bar, the photos beside it and the arrows.
    required property real room

    // Comes before lessonRequested.
    signal pressed
    signal lessonRequested(lesson: int)
    signal closed
    // The button that had the keyboard has nowhere to go any more.
    signal focusLeft

    readonly property int barWidth: Math.min(384, room - 48)
    readonly property int stride: 56
    // Photos on each side of the bar.
    readonly property int sides: Math.max(0, Math.min(5, Math.floor((room - barWidth - 114) / (2 * stride))))
    readonly property int filmWidth: barWidth + (sides ? 12 + 2 * sides * stride : 0)
    // In a narrow window the arrows move closer.
    readonly property int arrowWidth: Math.min(36, (room - filmWidth) / 2)
    readonly property int arrowGap: Math.min(15, (room - filmWidth) / 2 - arrowWidth)

    width: filmWidth + 2 * (arrowGap + arrowWidth)
    height: 38

    component Edge: Rectangle {
        width: 1
        height: parent.height
        color: "#59ffffff"
    }

    component Arrow: PhotoButton {
        id: arrow
        required property int direction
        readonly property bool possible: direction > 0 ? strip.lesson < strip.lessons : strip.lesson > 0
        objectName: direction < 0 ? "tourPrevious" : "tourNext"
        width: strip.arrowWidth
        height: strip.height
        glyph: direction > 0 ? "right" : "left"
        glyphSize: 18
        hint: direction > 0 ? qsTr("Next") : qsTr("Previous")
        keyLabel: direction > 0 ? "→" : "←"
        enabled: possible
        // The disabled strip fades out as it was, so only this dims an arrow.
        opacity: possible ? 1 : .34
        onPressed: strip.pressed()
        onClicked: strip.lessonRequested(strip.lesson + direction)
        // A disabled button loses the keyboard, also when a key took the last step.
        onActiveFocusChanged: {
            if (!activeFocus && !possible)
                strip.focusLeft();
        }
        background: Rectangle {
            color: "transparent"
            border.color: "white"
            border.width: arrow.visualFocus ? 1 : 0
        }
    }

    Item {
        id: film
        objectName: "tourFilm"
        // The photos stand in a ring, and this one is first.
        property real first: strip.lesson
        Behavior on first {
            enabled: strip.animate && strip.visible
            NumberAnimation {
                duration: 380
                easing.type: Easing.OutQuint
            }
        }
        // A place's center, from the middle of the bar. Places 0 to 4 are left of it, 5 to 9 right.
        function center(place: real): real {
            const edge = strip.barWidth / 2 + 38;
            if (place <= 4)
                return (place - 4) * strip.stride - edge;
            // From one side to the other, a photo passes behind the bar.
            return place >= 5 ? (place - 5) * strip.stride + edge : (2 * (place - 4) - 1) * edge;
        }

        anchors.centerIn: parent
        width: strip.filmWidth
        height: 32
        clip: true

        Repeater {
            id: photos
            model: [2851, 2845, 2841, 2853, 2844, 2846, 2850, 2848, 2852, 2847, 2842]
            Image {
                required property int modelData
                required property int index
                readonly property real turned: (index - film.first + photos.count) % photos.count
                // The last place is out of sight, on the way from one end to the other.
                readonly property real place: turned > photos.count - 1 ? turned - photos.count : turned
                objectName: "tourPhoto"
                x: film.width / 2 + film.center(place) - width / 2
                width: 48
                height: 32
                opacity: .8
                source: "scenes/tour/" + modelData + ".jpg"
                fillMode: Image.PreserveAspectCrop
                mipmap: true
                asynchronous: true
            }
        }
    }

    Arrow {
        direction: -1
    }

    PhotoBack {
        id: bar
        objectName: "tourFrame"
        anchors.centerIn: parent
        width: strip.barWidth
        height: 32
        photo: strip.photo
        // The blue middle of the sky.
        stride: 700
        slot: .21
        slots: 1
        framed: false
        shade: "#4010304b"

        Text {
            objectName: "tourStep"
            visible: strip.lesson > 0
            width: parent.width - next.width - close.width
            height: parent.height
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: qsTr("TOUR %1 OF %2").arg(strip.lesson).arg(strip.lessons)
            color: "white"
            font: next.font
        }
        OfferButton {
            id: next
            objectName: "tourBar"
            opacity: 1 // As the arrows, not dimmed by the fade. So is ×.
            anchors.right: close.left
            width: strip.lesson ? 72 : parent.width - close.width
            text: !strip.lesson ? qsTr("START THE TOUR") : strip.lesson < strip.lessons ? qsTr("NEXT") : qsTr("DONE")
            font.letterSpacing: 1
            font.weight: Font.DemiBold
            onPressed: strip.pressed()
            onClicked: strip.lessonRequested((strip.lesson + 1) % (strip.lessons + 1))
            Edge {
                visible: strip.lesson > 0
            }
        }
        OfferButton {
            id: close
            objectName: "tourClose"
            opacity: 1
            anchors.right: parent.right
            width: 36
            glyph: "close"
            glyphSize: 14
            hint: qsTr("Close")
            onClicked: strip.closed()
            Edge {}
        }
        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border.color: "#73ffffff"
        }
    }

    Arrow {
        direction: 1
        anchors.right: parent.right
    }
}
